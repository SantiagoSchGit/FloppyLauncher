using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;

namespace FloppyView.Common.ApiSaver
{
    internal static class ApiSaver
    {
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool WritePrivateProfileString(string section, string key, string value, string filePath);

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern uint GetPrivateProfileString(
            string section,
            string key,
            string defaultValue,
            StringBuilder returnedString,
            uint size,
            string filePath);

        public static string ReadApiKey(string key)
        {
            string filePath = GetConfigFilePath();
            var value = new StringBuilder(4096);

            GetPrivateProfileString(
                "API_KEYS",
                key,
                string.Empty,
                value,
                (uint)value.Capacity,
                filePath);

            return value.ToString();
        }

        public static void SaveApiKeys(
            IEnumerable<KeyValuePair<string, string>> apiKeys)
        {
            string filePath = GetConfigFilePath();
            Directory.CreateDirectory(Path.GetDirectoryName(filePath)!);

            foreach (var apiKey in apiKeys)
            {
                if (!WritePrivateProfileString("API_KEYS", apiKey.Key, apiKey.Value, filePath))
                {
                    throw new Win32Exception(Marshal.GetLastWin32Error());
                }
            }
        }

        private static string GetConfigFilePath()
        {
            string directory = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "FloppyView");

            return Path.Combine(directory, "config.ini");
        }
    }
}
