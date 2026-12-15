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
    }
}
