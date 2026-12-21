using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Media.Imaging;
using Forms = System.Windows.Forms;

namespace Junction;

public partial class Picker : Window
{
  private static string Text(string chinese, string english) =>
    CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "zh" ? chinese : english;

  [STAThread]
  public static int Main(string[] args)
  {
    if (args.Length > 1 || (args.Length == 1 && !Browser.IsWebLink(args[0])))
    {
      MessageBox.Show(Text("请提供一个有效的 HTTP 或 HTTPS 链接。",
        "Provide one valid HTTP or HTTPS link."), "Junction");
      return 1;
    }
    return new Application().Run(new Picker(args.Length == 1 ? args[0] : null));
  }

  public Picker(string? link)
  {
    InitializeComponent();
    Heading.Text = Text("选择打开链接的浏览器", "Choose a browser for each link");
    Instructions.Text = Text("在 Windows 默认应用设置中，将 HTTP 和 HTTPS 的默认应用都设为 Junction。",
      "In Windows Default apps, set Junction as the default for both HTTP and HTTPS.");
    Settings.Content = Text("打开默认应用设置", "Open Default apps");
    Test.Content = Text("测试链接", "Try a link");
    Copy.ToolTip = Text("复制链接 (Ctrl+C)", "Copy link (Ctrl+C)");
    EmptyText.Text = Text("未发现可用浏览器。请先安装浏览器，再重新扫描。",
      "No browsers found. Install a browser and scan again.");
    Retry.Content = Text("重新扫描", "Scan again");
    if (link == null) Welcome.Visibility = Visibility.Visible;
    else ShowLink(link);
  }

  private void OpenSettings(object sender, RoutedEventArgs e)
  {
    try
    {
      Process.Start(new ProcessStartInfo("ms-settings:defaultapps") { UseShellExecute = true })?.Dispose();
    }
    catch (Win32Exception error) { Notify(error.Message); }
  }

  private void TestLink(object sender, RoutedEventArgs e) => ShowLink("https://example.com/");
  private void Rescan(object sender, RoutedEventArgs e) => ShowLink(Address.Text);

  private void ShowLink(string link)
  {
    Welcome.Visibility = Status.Visibility = Visibility.Collapsed;
    Chooser.Visibility = Visibility.Visible;
    Address.Text = link;
    Choices.Children.Clear();
    foreach (var browser in BrowserRegistry.Find(new Uri(link).Scheme))
      Choices.Children.Add(CreateButton(browser, Choices.Children.Count + 1));
    Empty.Visibility = Choices.Children.Count == 0 ? Visibility.Visible : Visibility.Collapsed;
    if (IsLoaded) FocusChoice();
  }

  private static FrameworkElement BrowserIcon(Browser browser)
  {
    try
    {
      using var icon = System.Drawing.Icon.ExtractIcon(browser.Executable, 0, 64);
      if (icon != null)
        return new Image {
          Width = 40, Height = 40,
          Source = Imaging.CreateBitmapSourceFromHIcon(icon.Handle, Int32Rect.Empty,
            BitmapSizeOptions.FromEmptyOptions())
        };
    }
    catch (Exception error) when (error is IOException or ArgumentException or ExternalException or UnauthorizedAccessException)
    {
      // A missing icon should not prevent the browser from being selected.
    }
    return new TextBlock { FontSize = 26, Text = "🌐", Height = 40, HorizontalAlignment = HorizontalAlignment.Center };
  }

  private Button CreateButton(Browser browser, int index)
  {
    var content = new StackPanel { Width = 92 };
    content.Children.Add(BrowserIcon(browser));
    content.Children.Add(new TextBlock {
      Text = browser.Name, TextAlignment = TextAlignment.Center,
      TextTrimming = TextTrimming.CharacterEllipsis, Margin = new Thickness(0, 6, 0, 2)
    });
    content.Children.Add(new TextBlock {
      Text = index <= 9 ? index.ToString() : "", TextAlignment = TextAlignment.Center, Opacity = 0.65
    });
    var button = new Button {
      Tag = browser, Content = content, ToolTip = browser.Name + "\n" +
        Text("按住 Ctrl 可继续选择", "Hold Ctrl to keep choosing"),
      Margin = new Thickness(4), Padding = new Thickness(4, 10, 4, 6), Width = 104
    };
    System.Windows.Automation.AutomationProperties.SetName(button, browser.Name);
    button.Click += (_, _) => Launch(browser);
    return button;
  }

  private void Launch(Browser browser)
  {
    try
    {
      using var process = Process.Start(browser.StartInfo(Address.Text));
      if (!Keyboard.Modifiers.HasFlag(ModifierKeys.Control)) Close();
      else Status.Visibility = Visibility.Collapsed;
    }
    catch (Exception error) when (error is Win32Exception or InvalidOperationException or IOException)
    {
      Notify($"{browser.Name} — {error.Message}");
    }
  }

  private void Notify(string message)
  {
    Status.Text = message;
    Status.Visibility = Visibility.Visible;
  }

  private void CopyLink(object sender, RoutedEventArgs e)
  {
    try
    {
      Clipboard.SetText(Address.Text);
      Notify(Text("链接已复制", "Link copied"));
    }
    catch (ExternalException error) { Notify(error.Message); }
  }

  private void OnKey(object sender, KeyEventArgs e)
  {
    if (e.Key == Key.Escape) { Close(); return; }
    if (!Chooser.IsVisible) return;
    if (e.Key == Key.C && Keyboard.Modifiers == ModifierKeys.Control)
    {
      e.Handled = true;
      CopyLink(sender, e);
      return;
    }
    int index = e.Key switch {
      >= Key.D1 and <= Key.D9 => e.Key - Key.D1,
      >= Key.NumPad1 and <= Key.NumPad9 => e.Key - Key.NumPad1,
      _ => -1
    };
    if (index >= 0 && index < Choices.Children.Count && !e.IsRepeat)
    {
      e.Handled = true;
      Launch((Browser)((Button)Choices.Children[index]).Tag);
    }
  }

  private void FocusChoice()
  {
    if (Choices.Children.Count > 0) Choices.Children[0].Focus();
    else Retry.Focus();
  }

  [DllImport("user32.dll")]
  private static extern bool SetWindowPos(IntPtr window, IntPtr after, int x, int y, int width, int height, uint flags);

  private void OnLoaded(object sender, RoutedEventArgs e)
  {
    var area = Forms.Screen.FromPoint(Forms.Cursor.Position).WorkingArea;
    var handle = new WindowInteropHelper(this).Handle;
    // Move to the target monitor before measuring its DPI-dependent window size.
    const uint keepSizeAndOrder = 0x0001 | 0x0004;
    SetWindowPos(handle, IntPtr.Zero, area.Left, area.Top, 0, 0, keepSizeAndOrder);
    var dpi = System.Windows.Media.VisualTreeHelper.GetDpi(this);
    SetWindowPos(handle, IntPtr.Zero,
      area.Left + (area.Width - (int)(ActualWidth * dpi.DpiScaleX)) / 2,
      area.Top + (area.Height - (int)(ActualHeight * dpi.DpiScaleY)) / 2, 0, 0, keepSizeAndOrder);
    if (Chooser.IsVisible) FocusChoice();
    else Settings.Focus();
  }
}
