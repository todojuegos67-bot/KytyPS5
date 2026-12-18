#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace Kyty::SceneProbe {
// Clasificador de diagnóstico sobre la miniatura RGBA del detector. No decide si hay un fallo.
struct Match {
    int scene=0, x=0, y=0, error=255;
};
// Respaldo independiente del reconocimiento: recorre tres puntos, con límite por sesión.
struct Periodic {
    uint64_t next = 450;
    unsigned count = 0;
    Match sample(uint64_t flip) {
        if (flip < next || count >= 96) return {};
        constexpr int xs[] = {218, 91, 272};
        constexpr int ys[] = {90, 83, 60};
        const auto i = count++ % 3;
        next = flip + 75;
        return {3, xs[i], ys[i], -1};
    }
};
struct Templates {
    using Features = std::array<uint8_t,660>;
    std::array<Features,9> refs{};
    bool ready=false;
    explicit Templates(const char* path) {
        if (!path || !*path) return;
        if (auto* f=std::fopen(path,"rb")) {
            ready=std::fread(refs.data(),1,sizeof(refs),f)==sizeof(refs) && std::fgetc(f)==EOF;
            std::fclose(f);
        }
        std::fprintf(stderr,"[auto-pick] referencias %s\n",ready?"listas":"invalidas");
    }
    Match locate(const uint8_t* rgba) const {
        if (!ready) return {};
        auto pixel=[&](int x,int y){return rgba+4*(320*y+x);};
        Features obs{};
        int k=0;
        for(int y=0;y<176;y+=16) for(int x=0;x<320;x+=16) for(int c=0;c<3;c++){
            int sum=0;
            for(int j=0;j<16;j+=4) for(int i=0;i<16;i+=4) sum+=pixel(x+i,y+j)[c];
            obs[k++]=static_cast<uint8_t>(sum/16);
        }
        int best=999999, id=0;
        for(int i=0;i<9;i++){
            int err=0;
            for(int j=0;j<660;j++) err+=std::abs(int(obs[j])-refs[i][j]);
            if(err<best){best=err;id=i;}
        }
        // Agua a pantalla completa con la cámara orientada al valle. Buscar conjuntos
        // azul claro sobre una zona azul uniforme, evitando las barras del HUD.
        int blue=0;
        for(int x=32;x<184;x+=4) {
            const auto* p=pixel(x,65);
            if(p[2]>85 && p[2]-p[0]>50 && p[1]>p[0]+22) ++blue;
        }
        if(blue>=30) {
            int bestScore=0, x0=0, y0=0;
            for(int y=72;y<116;y++) for(int x=95;x<180;x++) {
                const auto* p=pixel(x,y);
                if(p[2]<160 || p[2]-p[0]<38 || p[2]-pixel(x,65)[2]<30) continue;
                int score=0;
                for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) {
                    const auto* q=pixel(x+i,y+j);
                    if(q[2]-q[0]>38 && q[2]>155) score+=q[2]-155;
                }
                if(score>bestScore) {bestScore=score;x0=x;y0=y;}
            }
            if(bestScore>140) return {2,x0,y0,best/660};
        }
        if(best>660*9) return {};
        if(id<5) return {1,218,id==2?76:90,best/660};
        // Manchas azuladas sobre el precipicio. Favorecer grupos frente a puntos de lluvia.
        int score=0,bx=0,by=0;
        for(int y=58;y<102;y++) for(int x=56;x<109;x++){
            const auto* p=pixel(x,y);
            if(p[2]<70 || p[2]-p[0]<32) continue;
            int value=0;
            for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++)
                value+=int(pixel(x+i,y+j)[2])-pixel(x+i,y+j)[0];
            if(value>score){score=value;bx=x;by=y;}
        }
        if(score<300) return {};
        return {2,bx,by,best/660};
    }
};
}
