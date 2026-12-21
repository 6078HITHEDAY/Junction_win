using System;
using System.Diagnostics;
using System.IO;
using System.Linq;

namespace Junction;

internal record Browser(string Name, string Executable, string[] Arguments)
{
  public static bool IsWebLink(string value) =>
    Uri.TryCreate(value, UriKind.Absolute, out var uri) &&
    uri.Scheme is "http" or "https" && uri.Host.Length > 0 &&
    !value.Any(char.IsControl) && !value.Contains('"') && value.Trim() == value;

  public static bool IsCandidate(string path) =>
    Path.IsPathFullyQualified(path) &&
    path.EndsWith(".exe", StringComparison.OrdinalIgnoreCase) &&
    !Path.GetFileName(path).Equals("Junction.exe", StringComparison.OrdinalIgnoreCase) &&
    !path.Equals(Environment.ProcessPath, StringComparison.OrdinalIgnoreCase);

  public ProcessStartInfo StartInfo(string link)
  {
    if (!IsWebLink(link)) throw new ArgumentException(nameof(link));
    var info = new ProcessStartInfo(Executable) { UseShellExecute = false };
    bool inserted = false;
    foreach (var argument in Arguments)
    {
      if (argument is "%1" or "%L" or "%l" or "%*")
      {
        if (!inserted) info.ArgumentList.Add(link);
        inserted = true;
      }
      else
      {
        info.ArgumentList.Add(argument);
      }
    }
    if (!inserted) info.ArgumentList.Add(link);
    return info;
  }
}
