using FloppyView.Services.DeviceProvider;
using FloppyView.Services.GameProvider;
using System;
using System.Collections.Generic;
using System.Text;

namespace FloppyView.Services.FloppyWriter
{
    internal interface IFloppyWriter
    {
        public int writeFloppy(GameViewModel juego, DeviceViewModel memoria);
    }
}
