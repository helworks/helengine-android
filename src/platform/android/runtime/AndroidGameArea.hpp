#pragma once

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace helengine::android {
    /// How the game picture occupies the Android drawing surface.
    enum class AndroidScreenFit {
        /// Renders an exact 16:9 picture centred on the surface, with black bars on the remaining sides.
        Fixed16By9,
        /// Renders over the whole surface at its own aspect ratio.
        FillScreen
    };

    /// Surface-pixel rectangle that receives the game picture, camera layout, UI layout and pointer input.
    struct AndroidGameArea {
        /// Left edge in surface pixels.
        std::int32_t X=0;
        /// Top edge in surface pixels.
        std::int32_t Y=0;
        /// Width in pixels.
        std::uint32_t Width=0;
        /// Height in pixels.
        std::uint32_t Height=0;

        /// Computes the game rectangle for a surface; Fixed16By9 keeps the largest centred 16:9 rectangle that fits.
        /// @param surfaceWidth Drawable surface width in pixels.
        /// @param surfaceHeight Drawable surface height in pixels.
        /// @param fit Selected presentation policy.
        /// @returns The rectangle in surface pixels; the whole surface for FillScreen or an exact 16:9 surface.
        static AndroidGameArea Compute(std::uint32_t surfaceWidth,std::uint32_t surfaceHeight,AndroidScreenFit fit) {
            if (surfaceWidth==0 || surfaceHeight==0) throw std::invalid_argument("Android game area requires a drawable surface.");
            AndroidGameArea area{0,0,surfaceWidth,surfaceHeight};
            if (fit==AndroidScreenFit::FillScreen) return area;
            const std::uint64_t wide=static_cast<std::uint64_t>(surfaceWidth)*9, tall=static_cast<std::uint64_t>(surfaceHeight)*16;
            if (wide>tall) {
                // Wider than 16:9: full height, rounded 16:9 width, pillarbox left and right.
                area.Width=static_cast<std::uint32_t>(std::min<std::uint64_t>((tall+4)/9,surfaceWidth));
                area.X=static_cast<std::int32_t>((surfaceWidth-area.Width)/2);
            } else if (wide<tall) {
                // Taller than 16:9: full width, rounded 16:9 height, letterbox top and bottom.
                area.Height=static_cast<std::uint32_t>(std::min<std::uint64_t>((wide+8)/16,surfaceHeight));
                area.Y=static_cast<std::int32_t>((surfaceHeight-area.Height)/2);
            }
            return area;
        }
        /// Reports whether a surface pixel lies inside the game picture.
        bool Contains(std::int32_t x,std::int32_t y) const {
            return x>=X && y>=Y && static_cast<std::int64_t>(x)<static_cast<std::int64_t>(X)+Width && static_cast<std::int64_t>(y)<static_cast<std::int64_t>(Y)+Height;
        }
        /// Whether this rectangle covers a whole surface of the given size.
        bool CoversSurface(std::uint32_t surfaceWidth,std::uint32_t surfaceHeight) const {
            return X==0 && Y==0 && Width==surfaceWidth && Height==surfaceHeight;
        }
        /// Compares every edge.
        bool operator==(const AndroidGameArea& other) const { return X==other.X && Y==other.Y && Width==other.Width && Height==other.Height; }
        /// Compares every edge.
        bool operator!=(const AndroidGameArea& other) const { return !(*this==other); }
    };

    /// Maps surface touch contacts into game-area pixels. A contact that starts outside the game picture is ignored
    /// for its whole lifetime so it can never reach the UI; a contact that starts inside keeps being reported (offset
    /// into game pixels) even if it is dragged over the bars.
    class AndroidGameAreaTouchFilter {
    public:
        /// Replaces the active area; contacts already in flight are forgotten because their coordinate space changed.
        void SetArea(const AndroidGameArea& area) { Area=area; Ignored.clear(); }
        /// Gets the active area; zero size means no area has been published yet and coordinates pass through.
        const AndroidGameArea& GetArea() const { return Area; }
        /// Filters and maps one contact sample.
        /// @param id Stable contact identifier.
        /// @param begins Whether this sample starts the contact.
        /// @param ends Whether this sample ends the contact.
        /// @param x Surface x in pixels.
        /// @param y Surface y in pixels.
        /// @param gameX Receives the game-area x when accepted.
        /// @param gameY Receives the game-area y when accepted.
        /// @returns False when the contact must not reach the engine.
        bool Accept(std::int32_t id,bool begins,bool ends,std::int32_t x,std::int32_t y,std::int32_t& gameX,std::int32_t& gameY) {
            const auto ignored=std::find(Ignored.begin(),Ignored.end(),id);
            if (begins) {
                if (ignored!=Ignored.end()) Ignored.erase(ignored);
                if (Area.Width && Area.Height && !Area.Contains(x,y)) {
                    if (!ends) Ignored.push_back(id);
                    return false;
                }
            } else if (ignored!=Ignored.end()) {
                if (ends) Ignored.erase(ignored);
                return false;
            }
            gameX=x-Area.X; gameY=y-Area.Y;
            return true;
        }
        /// Forgets every in-flight contact.
        void Reset() { Ignored.clear(); }
    private:
        /// Current game rectangle in surface pixels.
        AndroidGameArea Area{};
        /// Contacts that started outside the game picture and are still down.
        std::vector<std::int32_t> Ignored;
    };
}
