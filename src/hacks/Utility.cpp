// Utility + Screenshot window actions

#include <Geode/Geode.hpp>

#include "../core/Options.hpp"
#include "../ui/Menu.hpp"

#include <ctime>

using namespace geode::prelude;

namespace prism::win32 {
    bool copyImageToClipboard(unsigned char const* rgba, int width, int height);
}

namespace prism {

    static bool requireLevel() {
        if (PlayLayer::get()) return true;
        Notification::create("Entra en un nivel primero", NotificationIcon::Warning)->show();
        return false;
    }

    void utilRestartLevel() {
        if (!requireLevel()) return;
        PlayLayer::get()->resetLevel();
    }

    void utilUncomplete() {
        if (!requireLevel()) return;
        Ref<GJGameLevel> level = PlayLayer::get()->m_level;
        if (!level) return;
        ui::setMenuOpen(false);
        createQuickPopup("Uncomplete Level",
                         fmt::format("¿Borrar el progreso de <cy>{}</c>?", std::string(level->m_levelName)),
                         "Cancelar", "Borrar", [level](FLAlertLayer*, bool yes) {
                             if (!yes) return;
                             GameStatsManager::sharedState()->uncompleteLevel(level);
                             level->m_normalPercent = 0;
                             level->m_newNormalPercent2 = 0;
                             level->m_practicePercent = 0;
                             Notification::create("Progreso del nivel borrado", NotificationIcon::Success)->show();
                         });
    }

    void utilTogglePractice() {
        if (!requireLevel()) return;
        auto* pl = PlayLayer::get();
        pl->togglePracticeMode(!pl->m_isPracticeMode);
    }

    void utilFreeTextures() {
        CCTextureCache::sharedTextureCache()->removeUnusedTextures();
        Notification::create("Texturas sin usar liberadas", NotificationIcon::Success)->show();
    }

    void utilOpenResources() {
        utils::file::openFolder(dirs::getGameDir() / "Resources");
    }

    void utilOpenAppData() {
        utils::file::openFolder(dirs::getSaveDir());
    }

    void utilResetAll() {
        ui::setMenuOpen(false);
        createQuickPopup("Prism Hack", "¿Volver a dejar <cy>todas</c> las opciones por defecto?", "Cancelar",
                         "Resetear", [](FLAlertLayer*, bool yes) {
                             if (!yes) return;
                             for (auto& o : Registry::get().all()) {
                                 if (o.kind == Kind::Button) continue;
                                 o.resetToDefault();
                             }
                             Notification::create("Opciones reseteadas", NotificationIcon::Success)->show();
                         });
    }

    static std::filesystem::path screenshotDir() {
        auto dir = Mod::get()->getSaveDir() / "screenshots";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir;
    }

    void utilOpenScreenshots() {
        utils::file::openFolder(screenshotDir());
    }

    void utilScreenshot() {
        // render on the next main-thread tick, outside of the ImGui frame
        Loader::get()->queueInMainThread([] {
            auto* director = CCDirector::sharedDirector();
            auto* scene = director->getRunningScene();
            if (!scene) return;

            auto size = director->getWinSize();
            auto* rt = CCRenderTexture::create(static_cast<int>(size.width), static_cast<int>(size.height),
                                               kCCTexture2DPixelFormat_RGBA8888);
            if (!rt) return;

            rt->begin();
            scene->visit();
            rt->end();

            std::time_t t = std::time(nullptr);
            std::tm tm{};
#ifdef GEODE_IS_WINDOWS
            localtime_s(&tm, &t);
#else
            localtime_r(&t, &tm);
#endif
            auto name = fmt::format("screenshot_{:04}{:02}{:02}_{:02}{:02}{:02}.png", tm.tm_year + 1900,
                                    tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
            auto path = (screenshotDir() / name).string();

            static auto& mode = opt("screenshot.mode");
            auto* image = rt->newCCImage(true);
            bool ok = image && image->saveToFile(path.c_str(), false);
            bool copied = false;
            if (ok && mode.i == 1) {
                copied = win32::copyImageToClipboard(image->getData(), image->getWidth(), image->getHeight());
            }
            if (image) image->release();

            if (ok) {
                Notification::create((copied ? "Captura guardada y copiada: " : "Captura guardada: ") + name,
                                     NotificationIcon::Success)->show();
            } else {
                Notification::create("No se pudo guardar la captura", NotificationIcon::Error)->show();
            }
        });
    }
}
