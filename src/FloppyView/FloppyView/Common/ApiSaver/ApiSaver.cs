using System.Runtime.InteropServices;
using System.Text;

namespace FloppyView.Common.ApiSaver;

internal static class ApiSaver
{
    private const string Library = "ExternalStorageCatalog.dll";

    [DllImport(Library, EntryPoint = "loadSettings", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    private static extern int Load(StringBuilder key, StringBuilder saved,
        StringBuilder detected, StringBuilder legendary, int capacity);

    [DllImport(Library, EntryPoint = "saveSettings", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    internal static extern int Save(string key, string executable, string legendary);

    [DllImport(Library, EntryPoint = "legendaryAuth", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    internal static extern int Authenticate(string executable);

    internal static (string Key, string Saved, string Detected, string Legendary) Read()
    {
        const int capacity = 32768;
        var key = new StringBuilder(capacity);
        var saved = new StringBuilder(capacity);
        var detected = new StringBuilder(capacity);
        var legendary = new StringBuilder(capacity);
        if (Load(key, saved, detected, legendary, capacity) == 0)
            throw new InvalidOperationException("No se pudo leer la configuración.");
        return (key.ToString(), saved.ToString(), detected.ToString(), legendary.ToString());
    }
}
