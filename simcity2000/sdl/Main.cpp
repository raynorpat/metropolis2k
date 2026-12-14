#include "Desktop.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include <SDL3/SDL_main.h>

namespace {
struct Platform {
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    bool input=false, output=false;

    void Init()
    {
        if (!SDL_Init(SDL_INIT_VIDEO) ||
            !SDL_CreateWindowAndRenderer("SimCity 2000",1152,768,SDL_WINDOW_RESIZABLE,&window,&renderer))
            throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window,760,480);
        SDL_SetRenderVSync(renderer,1);
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename=nullptr;
        ImGui::StyleColorsDark();
        const char* font="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
        if (std::filesystem::exists(font)) ImGui::GetIO().Fonts->AddFontFromFileTTF(font,13);
        for (const char* serif:{"/usr/share/fonts/truetype/liberation2/LiberationSerif-Regular.ttf",
                                "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf"}) {
            if (std::filesystem::exists(serif)) {
                sc2k::sdl::newspaperFont=ImGui::GetIO().Fonts->AddFontFromFileTTF(serif,13);
                break;
            }
        }
        const char* bold="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
        if (std::filesystem::exists(bold))
            sc2k::sdl::ledgerFont=ImGui::GetIO().Fonts->AddFontFromFileTTF(bold,15);
        sc2k::sdl::ClassicStyle();
        input=ImGui_ImplSDL3_InitForSDLRenderer(window,renderer);
        output=ImGui_ImplSDLRenderer3_Init(renderer);
        if (!input || !output) throw std::runtime_error("ImGui backend initialization failed");
    }
    ~Platform()
    {
        if (output) ImGui_ImplSDLRenderer3_Shutdown();
        if (input) ImGui_ImplSDL3_Shutdown();
        if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
    }
};
}

int main(int argc,char** argv)
{
    try {
        bool smoke=false,lifecycle=false,dialogs=false;
        std::filesystem::path assets=SC2K_ASSETS, city;
        for (int i=1;i<argc;++i) {
            std::string option=argv[i];
            if (option=="--dialogs") dialogs=true;
            else if (option=="--smoke") smoke=true;
            else if (option=="--demo-lifecycle") lifecycle=true;
            else if (option=="--assets" && i+1<argc) assets=argv[++i];
#ifndef SIMCITY2K_DEMO
            else if (option=="--city" && i+1<argc) city=argv[++i];
#endif
            else throw std::runtime_error("Unknown or incomplete option "+option);
        }
        Platform platform;
        platform.Init();
        auto app=std::make_unique<sc2k::sdl::Desktop>(assets,city);
        if (lifecycle) return app->CheckLifecycle()?0:1;
        const auto start=SDL_GetTicks();
        const auto steps=app->Steps();
        bool testedWav=false;
        if (smoke) app->StartTest();
        auto poll=[&] {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL3_ProcessEvent(&event);
                if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                    app->Quit();
            }
        };
        auto draw=[&] {
            ImGui_ImplSDLRenderer3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();
            SDL_SetRenderDrawColor(platform.renderer,192,192,192,255);
            SDL_RenderClear(platform.renderer);
            app->Draw(platform.renderer);
            ImGui::Render();
            ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(),platform.renderer);
        };
        auto screenshot=[&](const std::filesystem::path& path) {
            sc2k::sdl::Surface surface(SDL_RenderReadPixels(platform.renderer,nullptr),SDL_DestroySurface);
            if (!surface || !SDL_SaveBMP(surface.get(),path.c_str())) throw std::runtime_error(SDL_GetError());
        };
        if (dialogs) return app->CheckDialogs(draw,[&](const char* name) {
            if (auto* dir=SDL_getenv("SC2K_DIALOG_SCREENSHOTS"))
                screenshot(std::filesystem::path(dir)/(std::string(name)+".bmp"));
        })?0:1;
        if (!smoke) app->SetModalFrame([&] {
            poll();
            app->PumpAudio();
            draw();
            if (!SDL_RenderPresent(platform.renderer)) throw std::runtime_error(SDL_GetError());
            SDL_Delay(8);
        });
        while (app->Running()) {
            const auto before=SDL_GetTicks();
            poll();
            if (smoke && !testedWav && before-start>=500) {
                app->TestMusic();
                testedWav=true;
            }
            app->Pump(before);
            draw();
            if (smoke && before-start>2200) {
                if (const auto* path=SDL_getenv("SC2K_SCREENSHOT")) screenshot(path);
                if (!app->CheckFrame(platform.renderer)) throw std::runtime_error("Map pixel mismatch");
            }
            if (!SDL_RenderPresent(platform.renderer)) throw std::runtime_error(SDL_GetError());
            if (smoke && before-start>2200) {
                std::printf("Video %s, audio %s, ticks %u\n",SDL_GetCurrentVideoDriver(),
                    SDL_GetCurrentAudioDriver()?SDL_GetCurrentAudioDriver():"none",app->Steps()-steps);
                if (app->Steps()==steps || !app->TestPassed())
                    throw std::runtime_error("Missing rendered city, simulation step or audio stream data");
                return 0;
            }
            auto elapsed=SDL_GetTicks()-before;
            if (elapsed<16) SDL_Delay(Uint32(16-elapsed));
        }
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"SDL desktop: %s\n",error.what());
        return 1;
    }
}
