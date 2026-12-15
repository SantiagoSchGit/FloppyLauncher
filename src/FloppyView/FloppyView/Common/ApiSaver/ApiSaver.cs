using System.ComponentModel;
using System.Runtime.InteropServices;

namespace FloppyView.Common.ApiSaver
{
    internal static class ApiSaver
    {
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool WritePrivateProfileString(string section, string key, string value, string filePath);

        public static void SaveApiKeys(
            IEnumerable<KeyValuePair<string, string>> apiKeys)
        {
            string directory = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "FloppyView");

            Directory.CreateDirectory(directory);
            string filePath = Path.Combine(directory, "config.ini");

            foreach (var apiKey in apiKeys)
            {
                if (!WritePrivateProfileString("API_KEYS", apiKey.Key, apiKey.Value, filePath))
                {
                    throw new Win32Exception(Marshal.GetLastWin32Error());
                }
            }
        }
    }
}