using Junction;
using System;
using System.IO;
using System.Linq;

static void Check(bool condition, string message)
{
  if (!condition) throw new Exception(message);
}

foreach (var link in new[] { "", "example.com", "http://", "file:///C:/test", "https://a/\n", "https://a/\"", "mailto:test" })
  Check(!Browser.IsWebLink(link), $"Unexpected link: {link}");

var executable = Path.GetFullPath("Example Browser.exe");
Check(Browser.IsCandidate(executable), "Valid executable excluded");
Check(!Browser.IsCandidate(Path.GetFullPath("JUNCTION.EXE")), "Self-recursion");
Check(!Browser.IsCandidate("relative.exe"), "Relative executable accepted");
foreach (var link in new[] { "http://example.com/", "https://例子.测试/路径?a=%2F&b=1#片段",
                            "HTTPS://example.com/" + new string('a', 8000) })
{
  var browser = new Browser("Test", executable, ["-osint", "-url", "%1"]);
  var info = browser.StartInfo(link);
  Check(!info.UseShellExecute && info.FileName == executable, "Wrong browser");
  Check(info.ArgumentList.SequenceEqual(["-osint", "-url", link]), "URL or flags changed");
  Check(new Browser("Test", executable, []).StartInfo(link).ArgumentList.Single() == link, "Missing URL");
}

if (OperatingSystem.IsWindows())
{
  var command = BrowserRegistry.Split($"\"{executable}\" --flag \"%1\"");
  Check(command.SequenceEqual([executable, "--flag", "%1"]), "Command parsing failed");
  foreach (var scheme in new[] { "http", "https" })
  {
    var browsers = BrowserRegistry.Find(scheme).ToList();
    Check(browsers.Count > 0, "Expected a browser on the Windows runner");
    Check(browsers.All(b => b.Name != "Junction"), "Found Junction");
    Check(browsers.Select(b => b.Executable).Distinct(StringComparer.OrdinalIgnoreCase).Count() == browsers.Count,
      "Duplicate browser");
  }
}
Console.WriteLine("Browser checks passed.");
