#include "Engine.h"

Engine::Engine() :
    viewport(settings, &inputs),
    prefabRegistry(blockRegistry),
    itemRegistry(textureRegistry),
    itemMeshRegistry(this->textureRegistry, this->itemRegistry),
    registries{blockRegistry, prefabRegistry, textureRegistry, itemRegistry, meshRegistry, itemMeshRegistry}
{
    #ifdef _WIN32
    this->frameTimer = CreateWaitableTimerExW(
        nullptr, nullptr,
        CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
        TIMER_ALL_ACCESS
    );
    if (!this->frameTimer)
        this->frameTimer = CreateWaitableTimerW(nullptr, TRUE, nullptr);
    #endif

    // Resolve block face TextureIds once after loading blocks and textures
    this->blockRegistry.resolveTextures(this->textureRegistry);

    // Free loaded textures from memory
    this->textureRegistry.freeData();

    // Instantiate members
    this->font = std::make_unique<MsdfFont>();
    this->world = std::make_unique<World>(this->registries, this->inputs, this->settings);
    this->playerController = std::make_unique<PlayerController>(*this->world, *this->font, this->viewport);
}

Engine::~Engine()
{
    #ifdef _WIN32
    if (this->frameTimer)
        CloseHandle(this->frameTimer);
    #endif
}

void Engine::preciseWait(const double seconds) const
{
    if (seconds <= 0.0)
        return;

    #ifdef _WIN32
    if (this->frameTimer) {
        LARGE_INTEGER dueTime;
        dueTime.QuadPart = -static_cast<LONGLONG>(seconds * 10'000'000.0);

        if (SetWaitableTimerEx(this->frameTimer, &dueTime, 0, nullptr, nullptr, nullptr, 0)) {
            WaitForSingleObject(this->frameTimer, INFINITE);
            return;
        }
    }
    std::this_thread::sleep_for(std::chrono::duration_cast<Clock::duration>(Duration(seconds)));

    #elif defined(__linux__)
    struct timespec req;
    req.tv_sec = static_cast<time_t>(seconds);
    req.tv_nsec = static_cast<long>((seconds - req.tv_sec) * 1'000'000'000.0);

    while (clock_nanosleep(CLOCK_MONOTONIC, 0, &req, &req) == EINTR) {}

    #else
    std::this_thread::sleep_for(std::chrono::duration_cast<Clock::duration>(Duration(seconds)));
    #endif
}

void Engine::loop()
{
    auto previousTime = Clock::now();
    double accumulator = 0.0;

    while (!this->viewport.shouldClose())
    {
        const auto targetFrameTime = this->settings.getFpsFrameTime();
        auto frameStart = Clock::now();
        double frameTime = std::chrono::duration_cast<Duration>(frameStart - previousTime).count();

        if (frameTime > 0.0)
            this->viewport.updateFrameTimer(frameTime);

        if (frameTime > 0.25)
            frameTime = 0.25;

        previousTime = frameStart;
        accumulator += frameTime;

        // INPUTS
        Viewport::pollEvents();
        this->viewport.setSize(this->inputs.viewportSize);
        this->playerController->handleInputs(this->inputs, this->viewport);

        // UPDATES
        while (accumulator >= Viewport::dt) {
            this->update();
            accumulator -= Viewport::dt;
        }

        // CAMERA
        const auto alpha = static_cast<float>(accumulator / Viewport::dt);
        this->world->updateFrame(this->viewport.getAspectRatio(), alpha);

        // CLEAR INPUTS
        this->inputs.clear();

        // RENDERING
        this->render();

        // FPS CAP
        auto frameEnd = Clock::now();
        const double elapsed = std::chrono::duration_cast<Duration>(frameEnd - frameStart).count();

        if (!this->viewport.isUsingVSync() && elapsed < targetFrameTime)
            this->preciseWait(targetFrameTime - elapsed);
    }

    this->viewport.closeWindow();
}

void Engine::update() const
{
    this->world->update();
    this->playerController->update();
}

void Engine::render() const
{
    // Clear window and buffer
    glClearColor(0.509f, 0.784f, 0.898f, 1.0f); // Skybox color
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // DEBUG - Wireframe
    const auto showWireframe = this->playerController->isWireframed();
    if (showWireframe)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    //

    // Render World
    this->textureRegistry.bind();
    this->textureRegistry.bindSlots();
    this->world->render();

    // DEBUG - Wireframe
    if (showWireframe)
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    //

    // Render Player
    this->playerController->render();

    // Swap buffers
    this->viewport.swapBuffers();
}
