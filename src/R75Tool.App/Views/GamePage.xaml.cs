using System.Windows;
using System.Windows.Controls;
using R75Tool.Core;
using Wpf.Ui.Controls;

namespace R75Tool.App.Views;

/// <summary>
/// SOCD (Snap Tap), NKRO y bloqueo de Win. Todo lo hace el firmware de R75 Tool; esta página
/// solo le envía los cambios por su canal de control (AppLink). Con el firmware de fábrica
/// la página lo explica y no enseña los controles.
/// </summary>
public partial class GamePage : Page
{
    private bool _loading; // mientras rellenamos los controles no se envía nada al teclado

    public GamePage()
    {
        InitializeComponent();
        Loaded += async (_, _) =>
        {
            App.Keyboard.ConnectionChanged += OnConnectionChanged;
            App.Profiles.Changed += OnProfilesChanged;
            await LoadAsync();
        };
        Unloaded += (_, _) =>
        {
            App.Keyboard.ConnectionChanged -= OnConnectionChanged;
            App.Profiles.Changed -= OnProfilesChanged;
        };
    }

    private void OnConnectionChanged(object? s, EventArgs e) => Dispatcher.Invoke(async () => await LoadAsync());
    private void OnProfilesChanged(object? s, EventArgs e) => Dispatcher.BeginInvoke(async () =>
    {
        // El modo automático acaba de cambiar el SOCD: lo reflejamos en el interruptor
        UpdateAutoStatus();
        if (AppSettings.Current.SocdAuto) await LoadAsync();
    });

    // ===================================================================== leer

    private async Task LoadAsync()
    {
        var info = App.Keyboard.IsConnected ? App.Keyboard.Info : null;
        bool supported = info is { HasAppLink: true };
        NoFirmwareInfo.IsOpen = info != null && !supported;
        ContentPanel.Visibility = supported ? Visibility.Visible : Visibility.Collapsed;

        if (info == null)
        {
            ShowMessage("Teclado desconectado", "Conecta el teclado para ver estas opciones.", InfoBarSeverity.Warning);
            return;
        }
        if (StatusInfo.Severity == InfoBarSeverity.Warning) StatusInfo.IsOpen = false;
        if (!supported) return;

        // Ajustes del PC (no del teclado): se rellenan siempre, aunque falle la lectura de abajo
        _loading = true;
        AutoSwitch.IsChecked = AppSettings.Current.SocdAuto;
        ProgramsBox.Text = string.Join(Environment.NewLine, AppSettings.Current.SocdPrograms);
        _loading = false;
        UpdateAutoStatus();

        try
        {
            var state = await App.Keyboard.RunAsync(AppLink.Read);
            _loading = true;
            SocdSwitch.IsChecked = state.SocdOn;
            ModeCombo.SelectedItem = ModeCombo.Items.OfType<ComboBoxItem>()
                .FirstOrDefault(i => byte.Parse((string)i.Tag) == (byte)state.Mode) ?? ModeCombo.Items[0];
            string keys = $"{state.KeysV[0]},{state.KeysV[1]},{state.KeysH[0]},{state.KeysH[1]}";
            KeysCombo.SelectedItem = KeysCombo.Items.OfType<ComboBoxItem>().FirstOrDefault(i => (string)i.Tag == keys);
            NkroSwitch.IsChecked = state.Nkro;
            WinLockSwitch.IsChecked = state.WinLock;
            _loading = false;
        }
        catch (Exception ex)
        {
            _loading = false;
            ShowMessage("No se han podido leer las opciones", ex.Message, InfoBarSeverity.Error);
        }
    }

    private void UpdateAutoStatus()
    {
        AutoCard.IsEnabled = AppSettings.Current.SocdAuto;
        var p = App.Profiles;
        AutoStatus.Text = !AppSettings.Current.SocdAuto
            ? "Desactivado: el SOCD solo cambia con el interruptor de arriba o con Fn + Shift derecho + T."
            : p.AutoSocd switch
            {
                true => $"Ahora: ACTIVADO (estás en {p.ForegroundProcess}).",
                false => $"Ahora: desactivado{(p.ForegroundProcess is { } fg ? $" (estás en {fg})" : "")}.",
                null => "Se aplicará al cambiar de programa.",
            };
    }

    // ===================================================================== cambiar

    /// <summary>Envía un cambio al teclado (en directo; "Guardar" lo hace permanente).</summary>
    private async Task SendAsync(Action<ViaKeyboard> change)
    {
        if (_loading) return;
        try
        {
            await App.Keyboard.RunAsync(change);
        }
        catch (Exception ex)
        {
            ShowMessage("No se ha podido cambiar", ex.Message, InfoBarSeverity.Error);
        }
    }

    private async void SocdSwitch_Changed(object sender, RoutedEventArgs e) =>
        await SendAsync(kb => AppLink.SetSocd(kb, SocdSwitch.IsChecked == true));

    private async void ModeCombo_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (ModeCombo.SelectedItem is ComboBoxItem { Tag: string tag })
            await SendAsync(kb => AppLink.SetMode(kb, (SocdMode)byte.Parse(tag)));
    }

    private async void KeysCombo_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (KeysCombo.SelectedItem is not ComboBoxItem { Tag: string tag }) return;
        var k = tag.Split(',').Select(byte.Parse).ToArray();
        await SendAsync(kb => AppLink.SetKeys(kb, k[0], k[1], k[2], k[3]));
    }

    private async void NkroSwitch_Changed(object sender, RoutedEventArgs e) =>
        await SendAsync(kb => AppLink.SetNkro(kb, NkroSwitch.IsChecked == true));

    private async void WinLockSwitch_Changed(object sender, RoutedEventArgs e) =>
        await SendAsync(kb => AppLink.SetWinLock(kb, WinLockSwitch.IsChecked == true));

    private void AutoSwitch_Changed(object sender, RoutedEventArgs e)
    {
        if (_loading) return;
        AppSettings.Current.SocdAuto = AutoSwitch.IsChecked == true;
        // Sin la bandeja, al cerrar la ventana se cerraría la app y dejaría de funcionar
        if (AppSettings.Current.SocdAuto) AppSettings.Current.CloseToTray = true;
        AppSettings.Save();
        App.Profiles.Reevaluate();
        UpdateAutoStatus();
    }

    private void ProgramsBox_LostFocus(object sender, RoutedEventArgs e)
    {
        AppSettings.Current.SocdPrograms = ProgramsBox.Text
            .Split('\n', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries)
            .Select(p => p.EndsWith(".exe", StringComparison.OrdinalIgnoreCase) ? p[..^4] : p)
            .Where(p => p.Length > 0)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();
        AppSettings.Save();
        App.Profiles.Reevaluate();
    }

    private async void SaveButton_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            await App.Keyboard.RunAsync(AppLink.Save);
            ShowMessage("Guardado", "El teclado recordará estas opciones aunque lo desconectes.", InfoBarSeverity.Success);
        }
        catch (Exception ex)
        {
            ShowMessage("No se ha podido guardar", ex.Message, InfoBarSeverity.Error);
        }
    }

    private void ShowMessage(string title, string message, InfoBarSeverity severity)
    {
        StatusInfo.Title = title;
        StatusInfo.Message = message;
        StatusInfo.Severity = severity;
        StatusInfo.IsOpen = true;
    }
}
