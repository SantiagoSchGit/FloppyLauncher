using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using System;
using System.Collections.Generic;
using System.Diagnostics.Metrics;
using System.Drawing;
using System.Text;

namespace FloppyView
{
    public partial class GameViewModel : ObservableObject
    {
        public string AccountId { get; set; } = string.Empty;

        [ObservableProperty]
        public partial String GameName { get; set; }

        [ObservableProperty]
        public partial String Launcher { get; set; }

        [ObservableProperty]
        public partial string GameId { get; set; } = string.Empty;

        [ObservableProperty]
        public partial string MicrosoftPackageFamilyName { get; set; } = string.Empty;

        [ObservableProperty]
        public partial string MicrosoftApplicationId { get; set; } = string.Empty;

        [ObservableProperty]
        public partial bool Installed { get; set; }

        [ObservableProperty]
        [NotifyPropertyChangedFor(nameof(InstallSizeText))]
        public partial long? EstimatedInstallSizeMb { get; set; }

        [ObservableProperty]
        [NotifyPropertyChangedFor(nameof(InstallSizeText))]
        public partial int? StoreSpaceMb { get; set; }

        public string InstallSizeText => EstimatedInstallSizeMb switch
        {
            >= 1024 and long mb => $"Tamaño estimado: {mb / 1024.0:N1} GiB",
            > 0 and long mb => $"Tamaño estimado: {mb:N0} MiB",
            _ when StoreSpaceMb is int requiredMb => $"Espacio requerido (tienda): {requiredMb:N0} MB",
            _ => "Tamaño desconocido"
        };
    }
}
