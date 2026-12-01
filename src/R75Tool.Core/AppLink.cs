namespace R75Tool.Core;

/// <summary>Cómo decide el SOCD qué tecla vale cuando pulsas las dos opuestas (A y D, por ejemplo).</summary>
public enum SocdMode : byte
{
    Off = 0,
    LastWins = 1,   // la última pulsada gana (Snap Tap)
    Neutral = 2,    // ninguna: el personaje se queda quieto
    Key0Wins = 3,   // siempre gana la primera del par (W o A)
    Key1Wins = 4,   // siempre gana la segunda del par (S o D)
    FirstWins = 5,  // gana la que se pulsó antes
}

/// <summary>Ajustes de SOCD y "modo juego" que guarda el firmware de R75 Tool.</summary>
/// <param name="KeysV">Par del eje vertical (keycodes básicos), p. ej. W y S.</param>
/// <param name="KeysH">Par del eje horizontal, p. ej. A y D.</param>
public sealed record GameState(bool SocdOn, SocdMode Mode, byte[] KeysV, byte[] KeysH, bool Nkro, bool WinLock);

/// <summary>
/// Canal de control del firmware de R75 Tool (firmware/…/app_link.c). Es el mismo protocolo
/// que RK Lumen: comandos "custom value" de VIA en el canal 0.
///   leer [0x08, 0x00, id] · cambiar [0x07, 0x00, id, …] · guardar [0x09, 0x00]
///
/// ¡CUIDADO! El firmware de FÁBRICA de RK también usa el canal 0 (ids 0x01-0x04) para otras
/// cosas. Por eso, antes de leer o cambiar nada, <see cref="Probe"/> comprueba la firma "R75T"
/// del id 0x52 (que RK no usa y contesta 0xFF). Sin esa firma no se envía nada a este canal.
/// </summary>
public static class AppLink
{
    private const byte Channel = 0;
    private const byte Info = 0x01, SocdOn = 0x02, ModeV = 0x03, ModeH = 0x04,
                       Nkro = 0x05, WinLock = 0x06, KeysV = 0x08, KeysH = 0x09, Signature = 0x52;

    /// <summary>
    /// Versión del canal si el teclado tiene el firmware de R75 Tool; null con cualquier otro.
    /// Solo hace LECTURAS: es seguro con el firmware de fábrica.
    /// </summary>
    public static int? Probe(ViaKeyboard kb)
    {
        try
        {
            var sig = kb.GetCustomValue(Channel, Signature, 4);
            if (sig is not [(byte)'R', (byte)'7', (byte)'5', (byte)'T']) return null;
            var info = kb.GetCustomValue(Channel, Info, 2);
            return info[0];
        }
        catch (ViaUnsupportedException)
        {
            return null; // fábrica: el id 0x52 no existe
        }
    }

    public static GameState Read(ViaKeyboard kb) => new(
        SocdOn: kb.GetCustomValue(Channel, SocdOn, 1)[0] != 0,
        Mode: (SocdMode)kb.GetCustomValue(Channel, ModeV, 1)[0],
        KeysV: kb.GetCustomValue(Channel, KeysV, 2),
        KeysH: kb.GetCustomValue(Channel, KeysH, 2),
        Nkro: kb.GetCustomValue(Channel, Nkro, 1)[0] != 0,
        WinLock: kb.GetCustomValue(Channel, WinLock, 1)[0] != 0);

    public static void SetSocd(ViaKeyboard kb, bool on) => kb.SetCustomValue(Channel, SocdOn, (byte)(on ? 1 : 0));

    /// <summary>El mismo modo para los dos ejes (es lo habitual).</summary>
    public static void SetMode(ViaKeyboard kb, SocdMode mode)
    {
        kb.SetCustomValue(Channel, ModeV, (byte)mode);
        kb.SetCustomValue(Channel, ModeH, (byte)mode);
    }

    public static void SetKeys(ViaKeyboard kb, byte up, byte down, byte left, byte right)
    {
        kb.SetCustomValue(Channel, KeysV, up, down);
        kb.SetCustomValue(Channel, KeysH, left, right);
    }

    public static void SetNkro(ViaKeyboard kb, bool on) => kb.SetCustomValue(Channel, Nkro, (byte)(on ? 1 : 0));
    public static void SetWinLock(ViaKeyboard kb, bool on) => kb.SetCustomValue(Channel, WinLock, (byte)(on ? 1 : 0));

    /// <summary>Guarda SOCD, NKRO y bloqueo de Win para que se mantengan al desconectar.</summary>
    public static void Save(ViaKeyboard kb) => kb.SaveCustom(Channel);
}
