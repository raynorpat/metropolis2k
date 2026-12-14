#include "sim/SpriteMetrics.h"
#include "data/SpriteBank.h"
#include <utility>
namespace sc2k::sim {
bool BuildSpriteMetrics(const data::SpriteBankResult& special,
    const data::SpriteBankResult& large,const data::SpriteBankResult& smallmed,
    std::vector<MarkerSpriteMetrics>& metrics,std::string& error)
{
    std::vector<MarkerSpriteMetrics> output(1500,MarkerSpriteMetrics{0,0,false});
    for(const auto* bank:{&special,&large,&smallmed}){
        if(!*bank){error="Sprite metric bank is not loaded";return false;}
        if(bank->sprites.size()>32767){error="Sprite metric record count exceeds the original signed-word interval";return false;}
        for(const auto& sprite:bank->sprites){
            if(sprite.id>=output.size()){error="Sprite metric ID exceeds the original 1500-slot table";return false;}
            if(sprite.height<0||sprite.height>65535||sprite.width<0||sprite.width>65535){error="Sprite metric dimensions exceed the original word interval";return false;}
            output[sprite.id]={static_cast<std::uint16_t>(sprite.height),static_cast<std::uint16_t>(sprite.width),true};
        }
    }
    metrics=std::move(output);error.clear();return true;
}
}
