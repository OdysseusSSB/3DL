#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <bgfx/c99/bgfx.h>
#include <stdint.h>

typedef struct { float x, y; uint32_t abgr; } Vertex;

/* Fill in the OS-specific window handles bgfx needs */
static bool set_platform_data(SDL_Window *window, bgfx_init_t *init)
{
    bgfx_swap_chain_t *sc = &init->swapChain;
    SDL_PropertiesID props = SDL_GetWindowProperties(window);
#if defined(SDL_PLATFORM_WIN32)
    sc->nwh = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#elif defined(SDL_PLATFORM_MACOS)
    sc->nwh = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
#else
    if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0) {
        sc->ndt  = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, NULL);
        sc->nwh  = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL);
        init->platformData.type = BGFX_NATIVE_WINDOW_HANDLE_TYPE_WAYLAND;
    } else {
        sc->ndt = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
        sc->nwh = (void *)(uintptr_t)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    }
#endif
    return sc->nwh != NULL;
}

/* Load the compiled shader that matches the active renderer */
static bgfx_shader_handle_t load_shader(const char *name)
{
    const char *dir;
    switch (bgfx_get_renderer_type()) {
    case BGFX_RENDERER_TYPE_DIRECT3D11:
    case BGFX_RENDERER_TYPE_DIRECT3D12: dir = "dxbc";  break;
    case BGFX_RENDERER_TYPE_METAL:      dir = "metal"; break;
    case BGFX_RENDERER_TYPE_OPENGL:     dir = "glsl";  break;
    case BGFX_RENDERER_TYPE_VULKAN:     dir = "spirv"; break;
    default: return (bgfx_shader_handle_t)BGFX_INVALID_HANDLE;
    }

    char path[1024];
    SDL_snprintf(path, sizeof path, "%sshaders/%s/%s.sc.bin", SDL_GetBasePath(), dir, name);

    size_t size = 0;
    void *data = SDL_LoadFile(path, &size);
    if (!data) {
        SDL_Log("Can't load %s: %s", path, SDL_GetError());
        return (bgfx_shader_handle_t)BGFX_INVALID_HANDLE;
    }
    const bgfx_memory_t *mem = bgfx_copy(data, (uint32_t)size);
    SDL_free(data);
    return bgfx_create_shader(mem);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    int width = 1280, height = 720;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("bgfx + C", width, height, SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_Log("SDL_CreateWindow: %s", SDL_GetError());
        return 1;
    }
    SDL_GetWindowSizeInPixels(window, &width, &height);

    bgfx_render_frame(-1); /* before init: render on this thread */

    bgfx_init_t init;
    bgfx_init_ctor(&init);
    if (!set_platform_data(window, &init)) {
        SDL_Log("No native window handle");
        return 1;
    }
    init.swapChain.width  = (uint32_t)width;
    init.swapChain.height = (uint32_t)height;
    init.reset            = BGFX_RESET_VSYNC;
    if (!bgfx_init(&init)) {
        SDL_Log("bgfx_init failed");
        return 1;
    }

    bgfx_vertex_layout_t layout;
    bgfx_vertex_layout_begin(&layout, bgfx_get_renderer_type());
    bgfx_vertex_layout_add(&layout, BGFX_ATTRIB_POSITION, 2, BGFX_ATTRIB_TYPE_FLOAT, false, false);
    bgfx_vertex_layout_add(&layout, BGFX_ATTRIB_COLOR0, 4, BGFX_ATTRIB_TYPE_UINT8, true, false);
    bgfx_vertex_layout_end(&layout);

    static const Vertex triangle[] = {
        {  0.0f,  0.6f, 0xff0000ffu },
        {  0.6f, -0.6f, 0xff00ff00u },
        { -0.6f, -0.6f, 0xffff0000u },
    };
    bgfx_vertex_buffer_handle_t vbh = bgfx_create_vertex_buffer(
        bgfx_make_ref(triangle, sizeof triangle), &layout, BGFX_BUFFER_NONE);
    bgfx_program_handle_t program = bgfx_create_program(
        load_shader("vs_triangle"), load_shader("fs_triangle"), true);

    bgfx_set_view_clear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x303030ff, 1.0f, 0);

    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                width = e.window.data1;
                height = e.window.data2;
                init.swapChain.width  = (uint32_t)width;
                init.swapChain.height = (uint32_t)height;
                bgfx_reset(BGFX_RESET_VSYNC, &init.swapChain);
            }
        }
        bgfx_set_view_rect(0, 0, 0, (uint16_t)width, (uint16_t)height, 0.0f, 1.0f);
        bgfx_touch(0);
        bgfx_set_vertex_buffer(0, vbh, 0, 3);
        bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A, 0);
        bgfx_submit(0, program, 0, BGFX_DISCARD_ALL);
        bgfx_frame(0);
    }

    bgfx_destroy_program(program);
    bgfx_destroy_vertex_buffer(vbh);
    bgfx_shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
