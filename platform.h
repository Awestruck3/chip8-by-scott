#include <cstdint>
#include <SDL.h>

class Platform //This class basically handles everything SDL. It's display and input handling
{
    public:
        Platform(const char* title, int windowWidth, int windowHeight, int textureWidth, int textureHeight);
        ~Platform();

        void update(void const* buffer, int pitch);
        bool processInput(uint8_t* keys);

    private:
        SDL_Window* window{};
        SDL_Renderer* renderer{};
    	SDL_Texture* texture{};

};