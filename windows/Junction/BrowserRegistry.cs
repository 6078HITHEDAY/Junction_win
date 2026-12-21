using Microsoft.Win32;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Runtime.Versioning;
using System.Security;

namespace Junction;

[SupportedOSPlatform("windows")]
internal static class BrowserRegistry
{
  private const string Clients = @"Software\Clients\StartMenuInternet";
  private const string Open = @"shell\open\command";

  public static IEnumerable<Browser> Find(string scheme)
  {
    var found = new Dictionary<string, Browser>(StringComparer.OrdinalIgnoreCase);
    foreach (var hive in new[] { RegistryHive.CurrentUser, RegistryHive.LocalMachine })
    foreach (var view in new[] { RegistryView.Registry64, RegistryView.Registry32 })
    {
      try
      {
        using var root = RegistryKey.OpenBaseKey(hive, view);
        using var clients = root.OpenSubKey(Clients);
        if (clients == null) continue;
        foreach (string key in clients.GetSubKeyNames())
        {
          try
          {
            using var client = clients.OpenSubKey(key);
            if (client != null && Read(client, scheme, view) is Browser browser)
              found.TryAdd(browser.Executable, browser);
          }
          catch (Exception ex) when (IsUnavailable(ex)) { continue; }
        }
      }
      catch (Exception ex) when (IsUnavailable(ex)) { continue; }
    }
    return found.Values.OrderBy(browser => browser.Name, StringComparer.CurrentCultureIgnoreCase);
  }

  private static bool IsUnavailable(Exception error) =>
    error is IOException or SecurityException or UnauthorizedAccessException or ArgumentException
      or System.ComponentModel.Win32Exception;

  private static Browser? Read(RegistryKey client, string scheme, RegistryView view)
  {
    using var associations = client.OpenSubKey(@"Capabilities\URLAssociations");
    using var open = client.OpenSubKey(Open);
    string[] command = Split(open?.GetValue(null) as string);
    if (associations != null)
    {
      if (associations.GetValue(scheme) is not string id || id == "Junction.URL") return null;
      using var classes = RegistryKey.OpenBaseKey(RegistryHive.ClassesRoot, view);
      using var handler = classes.OpenSubKey($@"{id}\{Open}");
      var protocol = Split(handler?.GetValue(null) as string);
      // Preserve browser flags such as Firefox's -osint -url when registered.
      if (protocol.Length > 0 && (command.Length == 0 ||
          protocol[0].Equals(command[0], StringComparison.OrdinalIgnoreCase)))
        command = protocol;
    }
    if (command.Length == 0 || !Browser.IsCandidate(command[0]) || !File.Exists(command[0]))
      return null;
    var name = client.GetValue(null) as string;
    if (string.IsNullOrWhiteSpace(name) || name.StartsWith('@'))
      name = FileVersionInfo.GetVersionInfo(command[0]).ProductName;
    return new Browser(string.IsNullOrWhiteSpace(name) ? Path.GetFileNameWithoutExtension(command[0]) : name,
      command[0], command[1..]);
  }

  [DllImport("shell32.dll", CharSet = CharSet.Unicode)]
  private static extern IntPtr CommandLineToArgvW(string command, out int count);

  internal static string[] Split(string? command)
  {
    if (string.IsNullOrWhiteSpace(command)) return [];
    command = Environment.ExpandEnvironmentVariables(command.Trim());
    if (File.Exists(command)) return [command]; // Unquoted path with spaces.
    var argv = CommandLineToArgvW(command, out int count);
    if (argv == IntPtr.Zero) return [];
    try
    {
      var parts = new string[count];
      for (int i = 0; i < count; i++)
        parts[i] = Marshal.PtrToStringUni(Marshal.ReadIntPtr(argv, i * IntPtr.Size))!;
      return parts;
    }
    finally { Marshal.FreeHGlobal(argv); }
  }
}
