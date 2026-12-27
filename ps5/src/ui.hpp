#pragma once
#include "library.hpp"
#include "assets.hpp"
#include "qrcodegen.hpp"
#include <SDL2/SDL_ttf.h>
#include <cmath>
#include <map>
#include <stdexcept>

namespace zd {
class UI {
    SDL_Renderer* r;
    using Color = unsigned;
    static constexpr Color white=0xfaf9ff, dim=0xada9c6, lilac=0xc0a5ff, ink=0x100e1d;
    std::map<int,TTF_Font*> fonts;

    void color(Color c) {
        SDL_SetRenderDrawColor(r, c >> 16, c >> 8, c, 255);
    }
    void rect(int x,int y,int w,int h,Color c) {
        SDL_Rect d{x,y,w,h};
        color(c);
        SDL_RenderFillRect(r,&d);
    }
    // Adjacent strips overlap to avoid gaps at a 1.5x display scale.
    void rounded(int x,int y,int w,int h,int radius,Color c) {
        rect(x,y+radius,w,h-radius*2,c);
        for (int a=0; a<radius; ++a) {
            int dx=radius-int(std::sqrt(radius*radius-(radius-a-0.5)*(radius-a-0.5))+0.5);
            rect(x+dx,y+a,w-2*dx,2,c);
            rect(x+dx,y+h-a-2,w-2*dx,2,c);
        }
    }
    void line(int x,int y,int xx,int yy,Color c) {
        color(c);
        SDL_RenderDrawLine(r,x,y,xx,yy);
    }
    void logo(int x,int y,int s,Color c) {
        const int t=s/5;
        rect(x,y,s,t,c);
        rect(x,y+s-t,s,t,c);
        for(int i=t;i<s-t;i++) rect(x+s-i-t/2,y+i,t,2,c);
    }
    TTF_Font* font(int size,bool bold) {
        auto& f=fonts[bold?size:-size];
        if (!f) {
            auto* data=bold?zd_bold:zd_regular;
            int length=int((bold?zd_bold_end:zd_regular_end)-data);
            f=TTF_OpenFontRW(SDL_RWFromConstMem(data,length),1,size);
            if (!f) throw std::runtime_error("Não foi possível abrir a fonte");
        }
        return f;
    }
    // Desenha as letras já na resolução real da tela, para não ampliar (e borrar).
    void text(int x,int y,int size,Color c,std::string str,int width=1150,bool bold=false) {
        if (str.empty()) return;
        float scale=1, unused=1;
        SDL_RenderGetScale(r,&scale,&unused);
        if (scale<=0) scale=1;
        const int pixels=int(std::lround(size*scale));
        const int limit=int(width*scale);
        auto* f=font(pixels,bold);
        int w=0;
        if (TTF_SizeUTF8(f,str.c_str(),&w,nullptr)<0) return;
        if (w>limit) {
            int n=0;
            TTF_MeasureUTF8(f,str.c_str(),limit-pixels,&w,&n);
            size_t pos=0;
            while(pos<str.size() && n>0) {
                ++pos;
                while(pos<str.size() && (str[pos]&0xc0)==0x80) ++pos;
                --n;
            }
            str.resize(pos);
            str+="…";
        }
        SDL_Color col{Uint8(c>>16),Uint8(c>>8),Uint8(c),255};
        auto* surface=TTF_RenderUTF8_Blended(f,str.c_str(),col);
        if(!surface) return;
        auto* t=SDL_CreateTextureFromSurface(r,surface);
        // posição alinhada a um pixel inteiro da tela
        SDL_FRect d{std::round(x*scale)/scale,std::round(y*scale)/scale,
                    surface->w/scale,surface->h/scale};
        SDL_FreeSurface(surface);
        if (t) { SDL_RenderCopyF(r,t,nullptr,&d); SDL_DestroyTexture(t); }
    }
    void key(int x,int y,const std::string& name,const std::string& action) {
        if(name.size()==1) {
            rounded(x,y,26,26,13,white);
            if(name=="X") {
                for(int d=0;d<3;d++) {
                    line(x+7,y+6+d,x+19,y+18+d,ink);
                    line(x+19,y+6+d,x+7,y+18+d,ink);
                }
            } else if(name=="O") {
                rounded(x+5,y+5,16,16,8,ink);
                rounded(x+8,y+8,10,10,5,white);
            } else if(name=="S") {
                rect(x+6,y+6,14,14,ink);
                rect(x+9,y+9,8,8,white);
            } else {
                for(int i=0;i<3;++i) {
                    line(x+13,y+4+i,x+5,y+18+i,ink);
                    line(x+13,y+4+i,x+21,y+18+i,ink);
                }
                rect(x+5,y+18,17,3,ink);
            }
            x+=37;
        } else {
            int width=name.size()>2 ? 78 : 37;
            rounded(x,y,width,26,6,white);
            text(x+8,y+4,16,ink,name,width,true);
            x+=width+11;
        }
        text(x,y+1,20,white,action,350);
    }
    void base(const std::string& nickname="") {
        for(int i=0;i<1280;i++) {
            int k=i*i/63000;
            rect(i,0,2,720,0x0e0d19+0x010102*k);
        }
        logo(64,42,32,lilac);
        text(111,42,27,white,"ZERODROID",210,true);
        rect(305,46,1,23,0x524961);
        text(323,48,17,lilac,"PS5 EDITION",150,true);
        if(!nickname.empty()) {
            rounded(958,53,10,10,5,0x78f3ca);
            text(981,45,21,white,nickname,230,true);
        } else text(1096,48,16,dim,"ALFA   /   0.1",128,true);
        rect(64,636,1152,1,0x4b425c);
    }

public:
    explicit UI(SDL_Renderer* renderer):r(renderer) {}
    ~UI(){ for(auto entry:fonts) if(entry.second) TTF_CloseFont(entry.second); }

    void login(const std::string& url,int seconds,const std::string& status) {
        base();
        for(int i=0;i<15;++i) {
            int radius=228+13*i;
            color(0x463372-0x020104*i);
            for(int j=0;j<2500;++j) {
                double angle=j*0.00252;
                int x=963+int(radius*std::cos(angle));
                int y=348+int(radius*0.7*std::sin(angle))-int(0.3*(x-963));
                if (y>92 && y<619) SDL_RenderDrawPoint(r,x,y);
            }
        }
        text(67,181,19,lilac,"ACESSO PELO CELULAR",500,true);
        text(64,220,55,white,"Entre no Boosteroid",620,true);
        text(67,318,26,white,"Leia o QR Code com a câmera do celular.",570);
        text(67,360,26,white,"Depois, confirme o acesso à sua conta.",570);
        text(67,449,21,dim,"O login vale até você fechar o aplicativo.",570);
        using QR=qrcodegen::QrCode;
        const auto code=QR::encodeText(url.c_str(),QR::Ecc::MEDIUM);
        const int n=code.getSize(), scale=336/(n+8), side=n*scale;
        rounded(788,166,350,350,23,0xffffff);
        for(int y=0;y<n;++y) for(int x=0;x<n;++x)
            if(code.getModule(x,y)) rect(963-side/2+x*scale,341-side/2+y*scale,scale,scale,0x0d0c19);
        char remaining[60];
        std::snprintf(remaining,sizeof remaining,"Expira em %d:%02d",seconds/60,seconds%60);
        rounded(853,534,220,40,20,0x302747);
        text(897,542,20,white,remaining,190,true);
        key(64,660,"X","Gerar novo código");
        key(330,660,"O","Sair");
        text(761,661,20,lilac,status,452,true);
        SDL_RenderPresent(r);
    }

    void message(std::string title,std::string detail,std::string ok="",std::string back="Voltar") {
        base();
        rect(66,224,62,5,lilac);
        text(64,265,48,white,title,1140,true);
        text(66,345,25,dim,detail,1140);
        if (!ok.empty()) key(64,660,"X",ok);
        if (!back.empty()) key(ok.empty()?64:396,660,"O",back);
        SDL_RenderPresent(r);
    }

    void library(const Library& lib,const std::string& nickname,SDL_Texture* art,const std::string& note) {
        base(nickname.empty()?"Minha conta":nickname);
        text(63,112,44,white,"Minha biblioteca",470,true);
        text(667,127,19,lilac,note.empty() ? "Favoritos e recentes salvos neste console" : note,554);
        key(64,194,"L1","");
        int tx=124;
        for(int i=0;i<3;++i) {
            const char* titles[]={"Todos","Favoritos","Recentes"};
            int w=i==0?65:99;
            text(tx,193,22,lib.tab==i?white:dim,titles[i],w+12,true);
            if(i==lib.tab) rect(tx,226,w,3,lilac);
            tx+=w+34;
        }
        key(tx-9,194,"R1","");
        if(!lib.query.empty()) text(605,194,21,lilac,"Busca por “"+lib.query+"”",580);
        if(!lib.size()) {
            text(64,330,32,white,lib.query.empty()?"Nenhum jogo nesta aba":"Nenhum resultado",980,true);
            std::string help[]={"Adicione jogos à sua conta Boosteroid e atualize a biblioteca.",
                                "Use o botão quadrado em Todos para marcar um favorito.",
                                "Os jogos iniciados neste console vão aparecer aqui."};
            text(64,392,23,dim,lib.query.empty()?help[lib.tab]:"Use o triângulo para limpar a busca.",980);
        } else {
            const int start=std::clamp(lib.cursor-2,0,std::max(0,lib.size()-6));
            for(int j=start;j<std::min(start+6,lib.size());++j) {
                const auto& g=lib.at(j);
                int y=251+(j-start)*59;
                bool selected=j==lib.cursor;
                if(selected) rounded(64,y,575,53,10,lilac);
                text(81,y+15,19,selected?0x493769:dim,std::to_string(j+1),50,true);
                text(138,y+13,23,selected?ink:white,g.title,440,selected);
                if(lib.starred(g.id)) {
                    for(int k=0;k<5;k++) {
                        auto a=1.256637*k-1.57;
                        auto b=a+2.513274;
                        for(int d=0;d<3;d++) line(609+int(12*cos(a)),y+25+d+int(12*sin(a)),
                            609+int(12*cos(b)),y+25+d+int(12*sin(b)),selected?ink:lilac);
                    }
                }
            }
            rounded(665,251,551,348,16,0x302940);
            const auto& g=lib.selected();
            if (art) {
                int w,h;
                SDL_QueryTexture(art,nullptr,nullptr,&w,&h);
                const double ratio=std::min(525.0/w,218.0/h);
                SDL_Rect dst{940-int(w*ratio)/2,374-int(h*ratio)/2,int(w*ratio),int(h*ratio)};
                SDL_RenderCopy(r,art,nullptr,&dst);
            } else {
                for(int i=0;i<44;i++) {
                    int x=692+i*8;
                    line(x,473,x+150,275,0x45365e + 0x010102*(i%14));
                }
                logo(897,331,86,lilac);
            }
            text(691,499,28,white,g.title,500,true);
            text(692,547,20,dim,g.store.empty()?"Boosteroid":g.store,340);
            text(1094,547,19,lilac,std::to_string(lib.cursor+1)+" / "+std::to_string(lib.size()),124,true);
        }
        key(64,660,"X","Jogar");
        key(201,660,"S","Favorito");
        key(372,660,"T",lib.query.empty()?"Buscar":"Limpar busca");
        key(588,660,"R3","Atualizar");
        key(782,660,"OPTIONS","Sair da conta");
        key(1084,660,"O","Fechar");
        SDL_RenderPresent(r);
    }
};
}
