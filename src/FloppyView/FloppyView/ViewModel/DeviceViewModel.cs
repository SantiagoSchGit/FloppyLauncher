using CommunityToolkit.Mvvm.ComponentModel;
using System;
using System.Collections.Generic;
using System.Text;

namespace FloppyView
{
    public partial class DeviceViewModel : ObservableObject
    {
        [ObservableProperty]
        public partial String DeviceName { get; set; }

        [ObservableProperty]
        public partial String DevicePath { get; set; }

        [ObservableProperty]
        public partial int FreeSpace { get; set; }

        [ObservableProperty]
        public partial int UsedSpace { get; set; }
    }
}
