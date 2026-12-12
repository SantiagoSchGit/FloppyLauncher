using FloppyView.Services.DeviceProvider;
using FloppyView.Services.GameProvider;
using System;
using System.Collections.Generic;
using System.Text;

namespace FloppyView.Services.FloppyWiter
{
    internal interface IFloppyWriter
    {
        public void writeFloppy(GameViewModel juego, DeviceViewModel memoria);
    }
}
