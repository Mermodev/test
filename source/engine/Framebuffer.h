#pragma once

#include <algorithm>
#include<cstddef>
#include<cstdint>
#include<new>
#include<vector>

struct FramePixelFormat
{
    static constexpr int BitsPerPixel = 32;
    static constexpr int BytesPerPixel = 4;
    static constexpr int RedShift = 24;
    static constexpr int GreenShift = 16;
    static constexpr int BlueShift = 8;
    static constexpr int AlphaShift = 0;
};

struct FrameView
{
    const std::uint32_t* Pixels = nullptr;
    int Width = 0;
    int Height = 0;

    bool valid() const{
        return Pixels != nullptr && Width > 0 && Height > 0;
    }
};

class FrameBuffer
{

public:
static constexpr int kDefaultWidth = 320;
static constexpr int kDefaultHeight = 180;
static constexpr int kMaxDimension = 16384;
static constexpr std::uint32_t kDefaultClearColor = 0x000000FF;

explicit FrameBuffer(int NewWidth = kDefaultWidth, int NewHeight = kDefaultHeight)
{
    resize(NewWidth, NewHeight);
}

FrameBuffer(const FrameBuffer& ) = delete;
FrameBuffer& operator=(const FrameBuffer&) = delete;

bool resize(int NewWidth, int NewHeight, std::uint32_t Color = kDefaultClearColor)
{
    if(NewWidth <= 0 || NewHeight <= 0 || NewWidth > kMaxDimension || NewHeight > kMaxDimension)
    {
        return false;
    }

    try{
        std::vector<std::uint32_t> NewPixels(
            static_cast<std::size_t>(NewWidth) * static_cast<std::size_t>(NewHeight), Color);
        Pixels.swap(NewPixels);
    }
    catch(const std::bad_alloc&){
        return false;
    }

    Width = NewWidth;
    Height = NewHeight;
    return true;
}

    bool valid() const{
        return Width > 0 && Height > 0;
    }

    int width() const{
        return Width;
    }

    int height() const{
        return Height;
    }

    std::size_t pixelCount() const{
        return Pixels.size();
    }

    std::size_t sizeInBytes() const{
        return Pixels.size() * static_cast<std::size_t>(FramePixelFormat::BytesPerPixel);
    }

    void clear(std::uint32_t Color = kDefaultClearColor)
    {
        std::fill(Pixels.begin(), Pixels.end(), Color);
    }

    bool setPixel(int X, int Y, std::uint32_t Color)
    {
        if(X < 0 || Y < 0 || X >= Width || Y >= Height)
            return false;
        Pixels[index(X, Y)] = Color;
        return true;
    }

    std::uint32_t getPixel(int X, int Y) const
    {
        if(X < 0 || Y < 0 || X >= Width || Y >= Height)
            return 0;
        return Pixels[index(X, Y)];
    }

    std::uint32_t* pixels(){
        return valid() ? Pixels.data() : nullptr;
    }

    const std::uint32_t* pixels() const{
        return valid() ? Pixels.data() : nullptr;
    }

    FrameView view() const{
        FrameView Result;
        if(valid())
        {
            Result.Pixels = Pixels.data();
            Result.Width = Width;
            Result.Height = Height;
        }
        return Result;
    }

    template <typename Target>
    bool presentTo(Target& Window)const
    {
        const FrameView Frame = view();
        if(!Frame.valid())
            return false;
        Window.present(Frame.Pixels, Frame.Width, Frame.Height);
        return true;
    }

private:
std::size_t index(int X, int Y) const{
    return static_cast<std::size_t>(Y) * static_cast<std::size_t>(Width) + static_cast<std::size_t>(X);
}

std::vector<std::uint32_t> Pixels;
int Width = 0;
int Height = 0;

};




 