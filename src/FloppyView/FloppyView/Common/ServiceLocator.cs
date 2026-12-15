using FloppyView.Services.DeviceProvider;
using FloppyView.Services.FloppyWriter;
using FloppyView.Services.FloppyWriter.FloppyWriterC;
using FloppyView.Services.GameProvider;
using FloppyView.View.ApiConfig;
using System;
using System.Collections.Generic;
using System.Text;
using Windows.Devices.I2c.Provider;

namespace FloppyView.Common
{
    class ServiceLocator
    {
        private static ServiceLocator _instance;
        public static ServiceLocator Instance
        {
            get
            {
                if (_instance == null)
                {
                    _instance = new ServiceLocator();
                }
                return _instance;
            }
        }
        public IGamesProvider GamesProvider { get; private set; }
        public IDeviceProvider DeviceProvider { get; private set; }
        public IFloppyWriter FloppyWriter { get; private set; }

        public ApiConfig ApiConfig { get; private set; }
        public object ApiSaver { get; internal set; }

        private ServiceLocator()
        {
            GamesProvider = new GamesProviderC();
            DeviceProvider = new DeviceProviderC();
            FloppyWriter = new FloppyWriterC();
            ApiConfig = new ApiConfig();
        }
    }
}
