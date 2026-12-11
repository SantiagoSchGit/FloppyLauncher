using System;
using System.Collections.Generic;
using System.Text;

namespace FloppyView.Services.DeviceProvider
{
    interface IDeviceProvider
    {
        public List<DeviceViewModel> GetDevices();
    }
}
