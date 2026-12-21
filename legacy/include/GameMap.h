#ifndef GAMEMAP_H
#define GAMEMAP_H


#include "MapCell.h"


class GameMap
{
    public:
        GameMap();

        MapCell* PlayerCell;
        MapCell cells[15][10];

        void Draw();
        void DrawIntro();
        void DrawVictory();


        // esta funcion obtiene las coordenadas de player y actualiza el mapa
        bool setPlayerCell(int PlayerX, int PlayerY);

        bool IsGameOver = false;


    protected:

        void LoadMapFromFile();

    private:
};

#endif // GAMEMAP_H
