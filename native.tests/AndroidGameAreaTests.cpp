#include "../src/platform/android/runtime/AndroidGameArea.hpp"
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

using helengine::android::AndroidGameArea;
using helengine::android::AndroidGameAreaTouchFilter;
using helengine::android::AndroidScreenFit;

/// Exercises the production game-area rectangle and touch mapping without a device.
class AndroidGameAreaTests {
public:
    /// Runs rectangle, containment and touch-filter checks.
    static int Run() {
        int checks=0;
        auto expect=[&](bool condition,const std::string& message) { ++checks; if (!condition) throw std::runtime_error(message); };
        auto same=[](const AndroidGameArea& area,std::int32_t x,std::int32_t y,std::uint32_t w,std::uint32_t h) { return area==AndroidGameArea{x,y,w,h}; };

        // Wide surface (the Flip's 2520x1080 landscape): full height, pillarbox.
        expect(same(AndroidGameArea::Compute(2520,1080,AndroidScreenFit::Fixed16By9),300,0,1920,1080),"Wide surface must pillarbox to a centred 1920x1080.");
        expect(same(AndroidGameArea::Compute(2521,1080,AndroidScreenFit::Fixed16By9),300,0,1920,1080),"Odd spare width must centre with the extra pixel on the right.");
        // Tall surface (portrait): full width, letterbox; 1080*9/16=607.5 rounds to 608.
        expect(same(AndroidGameArea::Compute(1080,2520,AndroidScreenFit::Fixed16By9),0,956,1080,608),"Tall surface must letterbox to a centred 1080x608.");
        expect(same(AndroidGameArea::Compute(1,100,AndroidScreenFit::Fixed16By9),0,49,1,1),"Degenerate tall surface must keep a drawable pixel.");
        // Exact 16:9 surfaces use the whole surface.
        expect(same(AndroidGameArea::Compute(1920,1080,AndroidScreenFit::Fixed16By9),0,0,1920,1080),"Exact 1920x1080 must fill.");
        expect(same(AndroidGameArea::Compute(1280,720,AndroidScreenFit::Fixed16By9),0,0,1280,720),"Exact 1280x720 must fill.");
        // The other switch value fills any surface.
        expect(same(AndroidGameArea::Compute(2520,1080,AndroidScreenFit::FillScreen),0,0,2520,1080),"FillScreen must keep the whole wide surface.");
        expect(same(AndroidGameArea::Compute(1080,2520,AndroidScreenFit::FillScreen),0,0,1080,2520),"FillScreen must keep the whole tall surface.");
        // Every surface: inside, centred, and 16:9 within one pixel of rounding.
        for (std::uint32_t w:{320u,719u,1080u,1600u,1920u,2208u,2400u,2520u,2640u,3120u})
            for (std::uint32_t h:{240u,720u,1080u,1200u,1440u,1768u,2520u}) {
                const auto a=AndroidGameArea::Compute(w,h,AndroidScreenFit::Fixed16By9);
                const std::string at=std::to_string(w)+"x"+std::to_string(h);
                expect(a.X>=0 && a.Y>=0 && a.X+a.Width<=w && a.Y+a.Height<=h,"Area escapes surface "+at);
                expect(a.Width==w || a.Height==h,"Area must touch two opposite edges of "+at);
                const auto left=static_cast<std::uint32_t>(a.X),right=w-a.X-a.Width,top=static_cast<std::uint32_t>(a.Y),bottom=h-a.Y-a.Height;
                expect((right-left)<=1 && (bottom-top)<=1,"Area is not centred on "+at);
                expect(std::llabs(static_cast<long long>(a.Width)*9-static_cast<long long>(a.Height)*16)<=8,"Area is not 16:9 within rounding on "+at);
            }
        bool rejected=false;
        try { AndroidGameArea::Compute(0,1080,AndroidScreenFit::Fixed16By9); } catch (const std::invalid_argument&) { rejected=true; }
        expect(rejected,"A zero-size surface must be rejected.");

        const auto flip=AndroidGameArea::Compute(2520,1080,AndroidScreenFit::Fixed16By9);
        expect(flip.Contains(300,0) && flip.Contains(2219,1079),"Corner pixels of the game picture must be inside.");
        expect(!flip.Contains(299,500) && !flip.Contains(2220,500) && !flip.Contains(1000,1080) && !flip.Contains(1000,-1),"Bar pixels must be outside.");

        AndroidGameAreaTouchFilter filter; std::int32_t x=0,y=0;
        // Before any area is published coordinates pass through unchanged.
        expect(filter.Accept(1,true,false,2400,10,x,y) && x==2400 && y==10,"Without an area touches must pass through.");
        filter.SetArea(flip);
        expect(filter.Accept(2,true,false,300,0,x,y) && x==0 && y==0,"Top-left game pixel must map to 0,0.");
        expect(filter.Accept(2,false,false,2219,1079,x,y) && x==1919 && y==1079,"Bottom-right game pixel must map to 1919,1079.");
        expect(filter.Accept(2,false,false,290,540,x,y) && x==-10 && y==540,"A contact started inside keeps mapping when dragged over a bar.");
        expect(filter.Accept(2,false,true,1260,540,x,y) && x==960 && y==540,"Release inside must map to the game centre.");
        // A contact that starts on a bar never reaches the game, even when it moves into the picture.
        expect(!filter.Accept(3,true,false,100,540,x,y),"A touch starting on the left bar must be ignored.");
        expect(!filter.Accept(3,false,false,1260,540,x,y),"Moving an ignored touch into the picture must stay ignored.");
        expect(!filter.Accept(3,false,true,1260,540,x,y),"Releasing an ignored touch must stay ignored.");
        expect(filter.Accept(3,true,false,1260,540,x,y) && x==960,"A new contact reusing the id inside the picture must be accepted.");
        expect(!filter.Accept(4,true,true,2400,540,x,y),"A tap on the right bar must be ignored.");
        expect(filter.Accept(4,true,false,2000,540,x,y) && x==1700,"The id of a finished bar tap must be reusable.");
        expect(!filter.Accept(5,true,false,2500,10,x,y),"A touch on the right bar must be ignored.");
        filter.SetArea(flip);
        expect(filter.Accept(5,false,false,1260,540,x,y),"Publishing an area must forget contacts from the previous coordinate space.");
        filter.SetArea(AndroidGameArea::Compute(1080,2520,AndroidScreenFit::Fixed16By9));
        expect(!filter.Accept(6,true,false,540,955,x,y),"A touch on the top letterbox bar must be ignored.");
        expect(filter.Accept(7,true,false,540,956,x,y) && x==540 && y==0,"Top row of a letterboxed picture must map to y=0.");
        std::cout<<"Passed "<<checks<<" game-area checks.\n";
        return 0;
    }
};

/// Reports failures through a nonzero exit code.
int main() {
    try { return AndroidGameAreaTests::Run(); }
    catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
