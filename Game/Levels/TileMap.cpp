#include "TileMap.hpp"
#include <algorithm>
#include <cmath>

namespace {
    Tile CharToTile(char c){
        switch(c){
            case '#' : return Tile::Solid;
            case '^' : return Tile::Spike;
            case '!' : return Tile::Hazard;
            case 'C' : return Tile::Checkpoint;
            default : return Tile::Empty;
        }
    }

    //The area of tile that damages
    SDL_FRect HitRect(int col,int row,Tile type){
        const float ts = static_cast<float>(TileMap::TileSize);
        SDL_FRect r {col*ts,row*ts,ts,ts};
        if(type == Tile::Spike){
            //Narrower, and only the lower 60 percent : the tips are forgiving
            r.x += 8.0f;
            r.w -= 16.0f;
            r.y += ts*0.4f;
            r.h = ts*0.6f;
        }
        return r;
    }

    bool Overlap(const SDL_FRect& a,const SDL_FRect& b){
        return a.x < b.x+b.w && a.x+a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
    }

    void DrawSolid(Renderer& r, float x, float y){
        r.DrawRect(SDL_FRect{x,y,TileMap::TileSize,TileMap::TileSize},70,80,105); //base-bar
    }
    //Four steppedd "triangles" built from rectangels (renderer only ddraws rects)
    void DrawSpikes(Renderer& r,float x, float y){
        r.DrawRect(SDL_FRect{x,y+52.0f,64.0f,12.0f},90,90,100);
        for(int s = 0; s < 4; ++s){
            const float cx = x + s*16.0f + 8.0f;
            for(int step = 0; step < 4; step++){
                const float w = 14.0f - step*4.0f; //14,10,6,2
                const float top = y + 52.0f - (step+1)*10.0f;
                if(step >= 2){
                    r.DrawRect(SDL_FRect{cx - w*0.5f,top,w,10.0f},200,40,40); // red tip
                }
                else{
                    r.DrawRect(SDL_FRect{cx - w*0.5f,top,w,10.0f},170,175,190); //steel
                }
            }
        }
    }

    void DrawHazars(Renderer& r, float x,float y){
        r.DrawRect(SDL_FRect{x+6.0f,y+6.0f,52.0f,52.0f},210,120,30);
        r.DrawRect(SDL_FRect{x+18.0f,y+18.0f,28.0f,28.0f},250,200,80); //Rect inside a rect
    }

    void DrawCheckpoint(Renderer& r, float x,float y,bool active){
        r.DrawRect(SDL_FRect{x+30.0f,y+8.0f,5.0f,56.0f},150,150,160); //pole
        if(active){
            r.DrawRect(SDL_FRect{x+35.0f,y+8.0f,26.0f,18.0f},80,220,120);
        }
        else{
            r.DrawRect(SDL_FRect{x+35.0f,y+8.0f,26.0f,18.0f},200,170,60);
        }
    }
}

void TileMap::LoadFromStrings(const std::vector<std::string>& rows){
    tiles = rows;
    height = static_cast<int>(tiles.size());
    width = 0;
    for(const  std::string& row : tiles){
        width = std::max(width,static_cast<int>(row.size()));
    }
    for(std::string& row : tiles){
        row.resize(width,'.'); //pad short rows
    }
}

Tile TileMap::GetTile(int col,int row) const{
    if(col < 0 || col >= width || row < 0 || row >= height){
        return Tile::Empty;
    }
    return CharToTile(tiles[row][col]);
}

bool TileMap::IsSolid(int col,int row) const{
    if(col < 0 || col >= width){
        return true;
    }
    if(row < 0 || row >= height){
        return false;
    }
    return tiles[row][col] == '#';
}

bool TileMap::Touches(const SDL_FRect& box,Tile type,int *outCol,int * outRow) const{
    const int ts = TileSize;
    const int left = static_cast<int>(std::floor(box.x/ts));
    const int right = static_cast<int>(std::floor ((box.x+box.w)/ts));
    const int top = static_cast<int>(std::floor(box.y/ts));
    const int bottom = static_cast<int>(std::floor(box.y+box.h)/ts);

    for(int row = top;row <= bottom;row++){
        for(int col = left;col <= right;col++){
            if(GetTile(col,row) != type){
                continue;
            }
            if(Overlap(box,HitRect(col,row,type))){
                if(outCol){
                    *outCol = col;
                }
                if(outRow){
                    *outRow = row;
                }
                return true;
            }
        }
    }
    return false;
}

void TileMap::Render(Renderer& renderer,const Camera& camera,int viewW,int viewH,int activeCpCol,int activeCpRow) const{
    const float camX = std::round(camera.x);
    const float camY = std::round(camera.y);

    int firstCol = static_cast<int>(std::floor(camX/TileSize));
    int lastCol = static_cast<int>(std::floor(camX+viewW)/TileSize);
    int firstRow = static_cast<int>(std::floor(camY/TileSize));
    int lastRow = static_cast<int>(std::floor(camY+viewH)/TileSize);

    firstCol = std::max(firstCol,0);
    firstRow = std::max(firstRow,0);
    lastCol = std::min(lastCol,width-1);
    lastRow = std::min(lastRow,height-1);

    for(int row = firstRow; row <= lastRow ; ++row){
        for(int col = firstCol; col <= lastCol;++ col){
            const float x = col*TileSize - camX;
            const float y = row*TileSize - camY;
            switch(GetTile(col,row)){
                case Tile::Solid :  DrawSolid(renderer,x,y); break;
                case Tile::Spike :  DrawSpikes(renderer,x,y); break;
                case Tile::Hazard : DrawHazars(renderer,x,y); break;
                case Tile::Checkpoint : DrawCheckpoint(renderer,x,y,col == activeCpCol && row == activeCpRow); break;
                case Tile::Empty : break;
            }
        }
    }
}