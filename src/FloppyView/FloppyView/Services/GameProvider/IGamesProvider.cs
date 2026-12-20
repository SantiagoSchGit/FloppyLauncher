using System;
using System.Collections.Generic;
using System.Text;

namespace FloppyView.Services.GameProvider
{
    interface IGamesProvider
    {
        public List<GameViewModel> GetGames();
        Task LoadStorageAsync(GameViewModel game);
    }
}
