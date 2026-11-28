// Every option of Prism Hack is declared here.
// Windows and options follow the same order as the original Mega Hack menu
// (alphabetical inside each window). Prism-only extras come after them.
// Hooks look options up by id with prism::opt("...").

#include "Options.hpp"
#include "../ui/IconsFontAwesome6.h"
#include "../ui/Menu.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace prism {

    // implemented in hacks/Utility.cpp
    void utilRestartLevel();
    void utilUncomplete();
    void utilTogglePractice();
    void utilFreeTextures();
    void utilOpenResources();
    void utilOpenAppData();
    void utilResetAll();
    void utilScreenshot();
    void utilOpenScreenshots();
    // implemented in hacks/Display.cpp
    void applyFpsBypass();
    void applyVsync();
    void applyFullscreen();
    namespace replay {
        bool save(bool notify);
        void load();
        void clear();
        void remove();
        void openFolder();
    }
    namespace win32 {
        void setHighPriority(bool high);
    }

    void Registry::build() {
        // ================================================================ Prism Hack (= "Mega Hack")
        {
            auto& w = window("prism", "Prism Hack", ICON_FA_GEM);
            auto& s = section(w, "");
            choice(s, "menu.key", "Menu Key", "Tecla que abre y cierra el menú.",
                   {"Tab", "Insert", "F1", "Right Shift", "Home"}, 0, ICON_FA_KEYBOARD);
            slider(s, "menu.scale", "Interface Scale", "Tamaño de toda la interfaz.", 1.f, 0.6f, 1.6f, "%.2fx",
                   ICON_FA_MAGNIFYING_GLASS_PLUS);
            color(s, "menu.accent", "Theme", "Color de resalte de las opciones activas.", {59, 140, 255, 255},
                  ICON_FA_PALETTE);
            toggle(s, "menu.dim", "Background Dim", "Oscurece el juego mientras el menú está abierto.",
                   ICON_FA_CIRCLE_HALF_STROKE, true);
            button(s, "menu.reset-layout", "Sort Interface", "Recoloca todas las ventanas.",
                   [] { ui::requestLayoutReset(); }, ICON_FA_TABLE_CELLS_LARGE);
        }

        // ================================================================ Bypass
        {
            auto& w = window("bypass", "Bypass", ICON_FA_LOCK_OPEN);
            auto& s = section(w, "");
            toggle(s, "bypass.char-filter", "Character Filter", "Permite escribir cualquier carácter.",
                   ICON_FA_FONT);
            toggle(s, "bypass.slider-limit", "Slider Limit", "Los deslizadores pueden pasar de sus límites.",
                   ICON_FA_SLIDERS);
            toggle(s, "bypass.text-length", "Text Length", "Quita el límite de longitud de los textos.",
                   ICON_FA_TEXT_WIDTH);
            toggle(s, "bypass.unlock-icons", "Unlock Icons", "Desbloquea todos los iconos y colores.",
                   ICON_FA_ICONS);
            toggle(s, "bypass.unlock-items", "Unlock Shops", "Desbloquea los objetos de las tiendas.",
                   ICON_FA_BAG_SHOPPING);
        }

        // ================================================================ Creator
        {
            auto& w = window("creator", "Creator", ICON_FA_PEN_RULER);
            auto& s = section(w, "");
            toggle(s, "creator.copy-hack", "Copy Hack", "Permite copiar cualquier nivel online.", ICON_FA_COPY);
            toggle(s, "creator.free-scroll", "Free Scroll", "Mueve la cámara del editor sin límites.",
                   ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT);
            toggle(s, "creator.hide-ui", "Hide UI", "Oculta la interfaz del editor al hacer playtest.",
                   ICON_FA_EYE_SLASH);
            toggle(s, "creator.level-edit", "Level Edit", "Muestra el botón de editar en cualquier nivel.",
                   ICON_FA_PEN_TO_SQUARE);
            toggle(s, "creator.no-c-mark", "No C Mark", "Quita la marca de nivel copiado.", ICON_FA_COPYRIGHT);
            toggle(s, "creator.verify-hack", "Verify Hack", "Marca tus niveles como verificados.",
                   ICON_FA_CIRCLE_CHECK);
        }

        // ================================================================ Cosmetic
        {
            auto& w = window("cosmetic", "Cosmetic", ICON_FA_WAND_MAGIC_SPARKLES);
            auto& s = section(w, "");
            auto& acc = toggle(s, "level.accurate-percent", "Accurate Percentage", "Porcentaje con decimales.",
                               ICON_FA_PERCENT);
            childInt(acc, "level.accurate-percent-decimals", "Decimals", "Cantidad de decimales.", 2, 1, 5);
            toggle(s, "cosmetic.hide-pause-btn", "Hide Pause Button", "Oculta el botón de pausa.", ICON_FA_PAUSE);
            toggle(s, "cosmetic.hide-pause-menu", "Hide Pause Menu", "Oculta el menú de pausa (sigue en pausa).",
                   ICON_FA_EYE_LOW_VISION);
            toggle(s, "level.hide-player", "Hide Player", "Oculta el icono del jugador.", ICON_FA_EYE_SLASH);
            toggle(s, "cosmetic.no-circle-effect", "No Circle Effect",
                   "Quita los círculos de orbes, portales y efectos.", ICON_FA_CIRCLE_NOTCH);
            toggle(s, "cosmetic.no-dash-fire", "No Dash Fire", "Quita el fuego de los dash orbs.", ICON_FA_FIRE);
            toggle(s, "cosmetic.no-death-effect", "No Death Effect", "Quita la explosión al morir.", ICON_FA_SKULL);
            toggle(s, "cosmetic.no-ghost-trail", "No Ghost Trail", "Quita la estela fantasma de los triggers.",
                   ICON_FA_GHOST);
            toggle(s, "cosmetic.no-glow", "No Glow", "Quita el brillo de los bloques.", ICON_FA_LIGHTBULB);
            toggle(s, "cosmetic.no-mirror", "No Mirror", "Ignora los portales espejo.", ICON_FA_LEFT_RIGHT);
            toggle(s, "cosmetic.no-new-best", "No New Best Popup", "Quita el aviso de nuevo récord.",
                   ICON_FA_TROPHY);
            toggle(s, "optim.no-particles", "No Particles", "No dibuja partículas (más FPS).", ICON_FA_SNOWFLAKE);
            toggle(s, "cosmetic.no-portal-lightning", "No Portal Lightning", "Quita los rayos de los portales.",
                   ICON_FA_BOLT_LIGHTNING);
            toggle(s, "cosmetic.no-respawn-flash", "No Respawn Flash", "Quita el destello al reaparecer.",
                   ICON_FA_BURST);
            toggle(s, "cosmetic.no-robot-fire", "No Robot Fire", "Quita el fuego del robot.", ICON_FA_ROBOT);
            toggle(s, "optim.no-shaders", "No Shaders", "Desactiva los shaders de los niveles (experimental).",
                   ICON_FA_FILTER);
            toggle(s, "cosmetic.no-shake", "No Shake", "Quita las sacudidas de cámara.", ICON_FA_CAMERA);
            toggle(s, "cosmetic.no-swing-fire", "No Swing Fire", "Quita el fuego del swing.", ICON_FA_FIRE_FLAME_CURVED);
            toggle(s, "cosmetic.no-trail", "No Trail", "Oculta la estela normal.", ICON_FA_FEATHER);
            toggle(s, "wave.no-pulse", "No Wave Pulse", "La estela del wave no late con la música.",
                   ICON_FA_HEART_PULSE);
            toggle(s, "wave.hide", "No Wave Trail", "Oculta la estela del wave.", ICON_FA_EYE_SLASH);
            toggle(s, "cosmetic.player-on-top", "Player on Top", "El jugador se dibuja por encima de los bloques.",
                   ICON_FA_LAYER_GROUP);
            toggle(s, "cosmetic.total-attempts", "Show Total Attempts",
                   "El texto de intentos muestra el total del nivel.", ICON_FA_LIST_OL);
            toggle(s, "wave.solid", "Solid Wave Trail", "Estela del wave sólida, sin transparencia.",
                   ICON_FA_SQUARE);
        }

        // ================================================================ Level
        {
            auto& w = window("level", "Level", ICON_FA_GAMEPAD);
            auto& s = section(w, "");
            auto& clicker = toggle(s, "level.auto-clicker", "Auto Clicker", "Pulsa automáticamente.",
                                   ICON_FA_COMPUTER_MOUSE, false, true);
            childInt(clicker, "level.auto-clicker-cps", "Clicks / Second", "Velocidad del auto clicker.", 10, 1, 60);
            childToggle(clicker, "level.auto-clicker-p2", "Player 2", "Pulsa también por el jugador 2.", false);
            toggle(s, "level.confirm-exit", "Confirm Exit", "Pide confirmación al salir del nivel.",
                   ICON_FA_DOOR_OPEN);
            toggle(s, "level.confirm-normal", "Confirm Normal", "Pide confirmación al salir del modo práctica.",
                   ICON_FA_FLAG_CHECKERED);
            toggle(s, "level.confirm-practice", "Confirm Practice", "Pide confirmación al entrar en práctica.",
                   ICON_FA_FLAG);
            toggle(s, "level.confirm-restart", "Confirm Reset", "Pide confirmación al reiniciar desde la pausa.",
                   ICON_FA_ROTATE_LEFT);
            toggle(s, "level.force-platformer", "Force Platformer", "Fuerza el modo plataformas.",
                   ICON_FA_PERSON_RUNNING, false, true);
            auto& stepper = toggle(s, "level.frame-stepper", "Frame Stepper",
                                   "Congela el nivel y avanza frame a frame con una tecla.", ICON_FA_FORWARD_STEP,
                                   false, true);
            childChoice(stepper, "level.frame-stepper-key", "Step Key", "Tecla para avanzar un frame.",
                        {"C", "V", "Right Arrow"}, 0);
            toggle(s, "level.instant-complete", "Instant Complete", "Completa el nivel al instante.",
                   ICON_FA_FLAG_CHECKERED, false, true);
            toggle(s, "level.jump-hack", "Jump Hack", "Permite saltar en el aire.", ICON_FA_ARROW_UP, false, true);
            auto& noclip = toggle(s, "level.noclip", "Noclip", "El jugador no puede morir.", ICON_FA_SHIELD, false,
                                  true);
            childToggle(noclip, "level.noclip-p1", "Player 1", "Noclip para el jugador 1.", true);
            childToggle(noclip, "level.noclip-p2", "Player 2", "Noclip para el jugador 2 (dual).", true);
            childToggle(noclip, "level.noclip-flash", "Death Flash", "Destello en pantalla al 'morir' con noclip.",
                        true);
            childColor(noclip, "level.noclip-flash-color", "Flash Color", "Color del destello.", {255, 40, 70, 110});
            auto& limits = toggle(s, "level.noclip-limits", "Noclip Limits",
                                  "Con noclip, mueres si bajas de la precisión o pasas de las muertes indicadas.",
                                  ICON_FA_SCALE_BALANCED);
            childSlider(limits, "level.noclip-limit-acc", "Min Accuracy", "0 = sin límite.", 0.f, 0.f, 100.f,
                        "%.1f%%");
            childInt(limits, "level.noclip-limit-deaths", "Max Deaths", "0 = sin límite.", 0, 0, 200);
            auto& respawn = toggle(s, "level.respawn-time", "Respawn Time", "Cambia el tiempo hasta reaparecer.",
                                   ICON_FA_HOURGLASS_HALF);
            childSlider(respawn, "level.respawn-time-value", "Time", "Segundos hasta reaparecer.", 0.5f, 0.f, 2.f,
                        "%.2fs");
            toggle(s, "level.hitboxes", "Show Hitboxes", "Muestra las hitboxes del nivel.", ICON_FA_VECTOR_SQUARE,
                   false, true);
            toggle(s, "level.hitboxes-on-death", "Show Hitboxes on Death", "Muestra las hitboxes al morir.",
                   ICON_FA_SKULL_CROSSBONES);
            toggle(s, "level.show-layout", "Show Layout",
                   "Oculta la decoración y deja sólo el layout (se aplica al entrar al nivel).", ICON_FA_CUBES);
            auto& sp = toggle(s, "level.startpos-switcher", "StartPos Switcher",
                              "Cambia entre los StartPos del nivel con el teclado.", ICON_FA_LOCATION_DOT);
            childChoice(sp, "level.startpos-keys", "Keys", "Teclas para cambiar de StartPos.",
                        {"Q / E", "Left / Right"}, 0);
            childToggle(sp, "level.startpos-label", "Show Label", "Muestra el StartPos actual en pantalla.", true);
        }

        // ================================================================ Status
        {
            auto& w = window("status", "Status", ICON_FA_CHART_SIMPLE);
            auto& s = section(w, "");
            choice(s, "status.corner", "Position", "Esquina de la pantalla.",
                   {"Top Left", "Top Right", "Bottom Left", "Bottom Right"}, 0, ICON_FA_UP_DOWN_LEFT_RIGHT);
            choice(s, "status.style", "Style", "Aspecto de las etiquetas.", {"Glass", "Text"}, 0, ICON_FA_SWATCHBOOK);
            slider(s, "status.scale", "Scale", "Tamaño de las etiquetas.", 1.f, 0.5f, 2.f, "%.2fx");
            slider(s, "status.opacity", "Opacity", "Opacidad de las etiquetas.", 0.9f, 0.1f, 1.f, "%.2f");
            toggle(s, "status.hide", "Hide Status", "Oculta todas las etiquetas.", ICON_FA_EYE_SLASH);
            toggle(s, "status.hide-testmode", "Hide Testmode", "Oculta el texto 'Testmode' al usar StartPos.",
                   ICON_FA_FLASK);
            toggle(s, "status.hide-paused", "Hide When Paused", "Oculta las etiquetas en pausa.", ICON_FA_PAUSE, true);
            auto& msg = toggle(s, "status.message", "Message", "Texto propio en pantalla.", ICON_FA_MESSAGE);
            childText(msg, "status.message-text", "Text", "Texto que se muestra.", "Prism Hack");
            toggle(s, "status.cheat-indicator", "Cheat Indicator", "Punto verde/rojo según haya cheats.",
                   ICON_FA_CIRCLE, true);
            toggle(s, "status.fps", "FPS Counter", "Fotogramas por segundo.", ICON_FA_GAUGE);
            toggle(s, "status.cps", "CPS Counter", "Clicks por segundo.", ICON_FA_COMPUTER_MOUSE);
            toggle(s, "status.best-run", "Best Run", "Mejor porcentaje de la sesión.", ICON_FA_TROPHY);
            toggle(s, "status.noclip-acc", "Noclip Accuracy", "Porcentaje de frames sin morir con noclip.",
                   ICON_FA_BULLSEYE);
            toggle(s, "status.noclip-deaths", "Noclip Deaths", "Muertes evitadas con noclip.",
                   ICON_FA_SKULL_CROSSBONES);
            toggle(s, "status.attempts", "Attempts", "Intento actual.", ICON_FA_REPEAT);
            toggle(s, "status.jumps", "Jumps", "Saltos en este intento.", ICON_FA_ARROW_UP);
            toggle(s, "status.percent", "Percentage", "Porcentaje actual.", ICON_FA_PERCENT);
            toggle(s, "status.level-time", "Level Time", "Tiempo del intento.", ICON_FA_STOPWATCH);
            toggle(s, "status.session-time", "Session Time", "Tiempo desde que entraste al nivel.",
                   ICON_FA_HOURGLASS_HALF);
            toggle(s, "status.clock", "Clock", "Hora actual.", ICON_FA_CLOCK);
            toggle(s, "status.frames", "Frame Counter", "Frames del intento actual.", ICON_FA_FILM);
            toggle(s, "status.position", "Position", "Posición X/Y del jugador.", ICON_FA_LOCATION_CROSSHAIRS);
            toggle(s, "status.velocity", "Velocity", "Velocidad vertical del jugador.", ICON_FA_ARROW_TREND_UP);
            toggle(s, "status.dead", "Dead", "Indica si el jugador está muerto.", ICON_FA_HEART_CRACK);
            toggle(s, "status.replay-state", "Replay State", "Muestra si estás grabando o reproduciendo.",
                   ICON_FA_CLAPPERBOARD);
        }

        // ================================================================ Universal
        {
            auto& w = window("universal", "Universal", ICON_FA_GLOBE);
            auto& s = section(w, "");
            toggle(s, "universal.lock-cursor", "Lock Cursor", "Mantiene el ratón dentro de la ventana al jugar.",
                   ICON_FA_LOCK);
            toggle(s, "optim.no-transition", "No Transition", "Cambia de pantalla al instante.",
                   ICON_FA_FORWARD_FAST);
            auto& pitch = toggle(s, "universal.pitch", "Pitch Shifter", "Cambia el tono de la música.",
                                 ICON_FA_MUSIC);
            childSlider(pitch, "universal.pitch-value", "Pitch", "Tono de la música.", 1.f, 0.5f, 2.f, "%.2fx");
            auto& prio = toggle(s, "universal.thread-priority", "Thread Priority",
                                "Da prioridad alta al juego en Windows (puede dar más FPS).", ICON_FA_MICROCHIP);
            prio.onChange = [](Option& o) { win32::setHighPriority(o.on); };
            auto& trans = toggle(s, "universal.transition", "Transition Customiser",
                                 "Cambia la duración de las transiciones entre pantallas.", ICON_FA_WAND_MAGIC);
            childSlider(trans, "universal.transition-time", "Duration", "Segundos de la transición.", 0.25f, 0.f,
                        1.f, "%.2fs");
        }

        // ================================================================ Cheat Safety
        {
            auto& w = window("safety", "Cheat Safety", ICON_FA_SHIELD_HALVED);
            auto& s = section(w, "");
            toggle(s, "safety.disable-cheats", "Disable Cheats", "Apaga todos los cheats de golpe.", ICON_FA_BAN);
            toggle(s, "safety.auto-safe-mode", "Auto Safe Mode",
                   "Activa Safe Mode automáticamente cuando hay algún cheat encendido.", ICON_FA_ROBOT, true);
            toggle(s, "safety.safe-mode", "Safe Mode",
                   "No guarda progreso, porcentajes ni completados.", ICON_FA_SHIELD_HALVED);
            toggle(s, "safety.safe-mode-popup", "Safe Mode Popup", "Avisa al entrar a un nivel con Safe Mode.",
                   ICON_FA_BELL, true);
        }

        // ================================================================ Display
        {
            auto& w = window("display", "Display", ICON_FA_DISPLAY);
            auto& s = section(w, "");
            auto& fps = toggle(s, "display.fps-bypass", "Unlock FPS", "Cambia el límite de FPS del juego.",
                               ICON_FA_GAUGE_HIGH);
            auto& fpsValue = childInt(fps, "display.fps", "FPS", "FPS objetivo (desactiva VSync).", 240, 30, 1000);
            fps.onChange = [](Option&) { applyFpsBypass(); };
            fpsValue.onChange = [](Option&) { applyFpsBypass(); };
            auto& borderless = toggle(s, "display.borderless", "Borderless", "Pantalla completa sin bordes.",
                                      ICON_FA_EXPAND);
            auto& fullscreen = toggle(s, "display.fullscreen", "Fullscreen", "Pantalla completa.", ICON_FA_EXPAND);
            borderless.onChange = [](Option&) { applyFullscreen(); };
            fullscreen.onChange = [](Option&) { applyFullscreen(); };
            auto& vsync = toggle(s, "display.vsync", "Vertical Sync", "Sincroniza los FPS con el monitor.",
                                 ICON_FA_TV);
            vsync.onChange = [](Option&) { applyVsync(); };
        }

        // ================================================================ Utility
        {
            auto& w = window("utility", "Utility", ICON_FA_TOOLBOX);
            auto& s = section(w, "");
            button(s, "util.uncomplete", "Uncomplete Level", "Borra el progreso del nivel actual.",
                   [] { utilUncomplete(); }, ICON_FA_ERASER);
            button(s, "util.restart", "Restart Level", "Reinicia el nivel actual.", [] { utilRestartLevel(); },
                   ICON_FA_ROTATE_RIGHT);
            button(s, "util.practice", "Practice Mode", "Entra o sale del modo práctica.",
                   [] { utilTogglePractice(); }, ICON_FA_FLAG);
            button(s, "util.resources", "Resources", "Abre la carpeta Resources del juego.",
                   [] { utilOpenResources(); }, ICON_FA_FOLDER_OPEN);
            button(s, "util.appdata", "AppData", "Abre la carpeta de guardado (AppData).", [] { utilOpenAppData(); },
                   ICON_FA_FOLDER);
            button(s, "util.reset-all", "Reset All Options", "Vuelve a dejar todas las opciones por defecto.",
                   [] { utilResetAll(); }, ICON_FA_ARROW_ROTATE_LEFT);
        }

        // ================================================================ Speedhack
        {
            auto& w = window("speedhack", "Speedhack", ICON_FA_FORWARD);
            auto& s = section(w, "");
            slider(s, "speed.value", "Speed", "Multiplicador de velocidad.", 1.f, 0.1f, 5.f, "%.2fx",
                   ICON_FA_GAUGE_HIGH);
            toggle(s, "speed.enabled", "Enabled", "Activa el speedhack.", ICON_FA_FORWARD, false, true);
            toggle(s, "speed.audio", "Speedhack Audio", "La música también cambia de velocidad.", ICON_FA_MUSIC,
                   true);
        }

        // ================================================================ Keybinds
        {
            auto& w = window("keybinds", "Keybinds", ICON_FA_KEYBOARD);
            auto& s = section(w, "");
            toggle(s, "keybinds.view", "View Keybinds", "Muestra la tecla asignada en cada opción.",
                   ICON_FA_EYE, true);
            button(s, "keybinds.remove", "Remove Keybinds", "Borra todas las teclas asignadas.", [] {
                Registry::get().clearKeybinds();
                Notification::create("Keybinds borrados", NotificationIcon::Success)->show();
            }, ICON_FA_TRASH_CAN);
            toggle(s, "keybinds.disable-editor", "Disable in Editor", "Las teclas no hacen nada en el editor.",
                   ICON_FA_PEN_RULER, true);
        }

        // ================================================================ Replay
        {
            auto& w = window("replay", "Replay", ICON_FA_CLAPPERBOARD);
            auto& s = section(w, "");
            auto& rec = toggle(s, "replay.record", "Record", "Graba los clicks de cada intento.",
                               ICON_FA_CIRCLE_DOT);
            auto& play = toggle(s, "replay.play", "Play", "Reproduce el replay cargado. Ignora tus clicks.",
                                ICON_FA_PLAY, false, true);
            rec.onChange = [](Option& o) {
                if (o.on) { auto& p = opt("replay.play"); if (p.on) { p.on = false; p.save(); } }
            };
            play.onChange = [](Option& o) {
                if (o.on) { auto& r = opt("replay.record"); if (r.on) { r.on = false; r.save(); } }
            };
            textInput(s, "replay.filename", "Filename", "Nombre del archivo del replay.", "replay",
                      ICON_FA_FILE_LINES);
            toggle(s, "replay.autosave", "Auto-save", "Guarda el replay al completar el nivel grabando.",
                   ICON_FA_FLOPPY_DISK, true);
            button(s, "replay.save", "Save", "Guarda el replay actual.", [] { replay::save(true); },
                   ICON_FA_FLOPPY_DISK);
            button(s, "replay.load", "Load", "Carga el replay con ese nombre.", [] { replay::load(); },
                   ICON_FA_FILE_IMPORT);
            button(s, "replay.clear", "Clear & New", "Vacía el replay en memoria.", [] { replay::clear(); },
                   ICON_FA_FILE_CIRCLE_PLUS);
            button(s, "replay.delete", "Delete", "Borra el archivo con ese nombre.", [] { replay::remove(); },
                   ICON_FA_TRASH_CAN);
            button(s, "replay.folder", "Open Folder", "Abre la carpeta de replays.", [] { replay::openFolder(); },
                   ICON_FA_FOLDER_OPEN);
        }

        // ================================================================ Screenshot
        {
            auto& w = window("screenshot", "Screenshot", ICON_FA_CAMERA);
            auto& s = section(w, "");
            button(s, "screenshot.take", "Screenshot", "Guarda una captura del juego (sin el menú).",
                   [] { utilScreenshot(); }, ICON_FA_CAMERA);
            choice(s, "screenshot.mode", "Mode", "Qué hacer con la captura.", {"Save", "Save & copy"}, 1,
                   ICON_FA_CLIPBOARD);
            button(s, "screenshot.folder", "Open Folder", "Abre la carpeta de capturas.",
                   [] { utilOpenScreenshots(); }, ICON_FA_FOLDER_OPEN);
        }

        // ================================================================ Prism extras
        {
            auto& w = window("wave", "Wave Trail", ICON_FA_WAVE_SQUARE);
            auto& s = section(w, "");
            auto& custom = toggle(s, "wave.custom-color", "Custom Color", "Color propio para la estela del wave.",
                                  ICON_FA_DROPLET);
            childColor(custom, "wave.color", "Color", "Color de la estela.", {0, 220, 255, 255});
            auto& rainbow = toggle(s, "wave.rainbow", "Rainbow Wave", "Estela del wave en arcoíris.",
                                   ICON_FA_RAINBOW);
            childSlider(rainbow, "wave.rainbow-speed", "Speed", "Velocidad del arcoíris.", 0.4f, 0.05f, 3.f, "%.2f");
            childSlider(rainbow, "wave.rainbow-sat", "Saturation", "Intensidad de los colores.", 1.f, 0.f, 1.f,
                        "%.2f");
            slider(s, "wave.width", "Trail Width", "Grosor de la estela.", 1.f, 0.2f, 3.f, "%.2fx",
                   ICON_FA_ARROWS_LEFT_RIGHT);
            slider(s, "wave.opacity", "Trail Opacity", "Opacidad de la estela.", 1.f, 0.f, 1.f, "%.2f", ICON_FA_EYE);
        }
        {
            auto& w = window("extras", "Prism Extras", ICON_FA_STAR);
            auto& s = section(w, "");
            auto& trailCol = toggle(s, "cosmetic.trail-color", "Custom Trail Color",
                                    "Color personalizado para la estela normal.", ICON_FA_BRUSH);
            childColor(trailCol, "cosmetic.trail-color-value", "Color", "Color de la estela.", {80, 200, 255, 255});
            toggle(s, "cosmetic.hide-attempts", "Hide Attempts", "Oculta el texto de intentos del nivel.",
                   ICON_FA_HASHTAG);
            auto& rgb = toggle(s, "cosmetic.rgb-icons", "RGB Icons", "Colores arcoíris en el jugador.",
                               ICON_FA_RAINBOW);
            childSlider(rgb, "cosmetic.rgb-speed", "Speed", "Velocidad del arcoíris.", 0.35f, 0.05f, 3.f, "%.2f");
            childSlider(rgb, "cosmetic.rgb-sat", "Saturation", "Intensidad de los colores.", 0.85f, 0.f, 1.f, "%.2f");
        }
        {
            auto& w = window("optim", "Optimization", ICON_FA_BOLT);
            auto& s = section(w, "");
            toggle(s, "optim.free-textures", "Free Textures On Exit",
                   "Libera las texturas que ya no se usan al salir de un nivel.", ICON_FA_BROOM);
            button(s, "optim.free-now", "Free Unused Textures", "Libera ahora las texturas sin usar.",
                   [] { utilFreeTextures(); }, ICON_FA_MEMORY);
            button(s, "optim.preset", "Performance Preset",
                   "Activa a la vez las opciones que más FPS dan sin cambiar la jugabilidad.", [] {
                       for (auto id : {"optim.no-particles", "optim.no-transition", "optim.free-textures",
                                       "cosmetic.no-shake"}) {
                           auto& o = opt(id);
                           o.on = true;
                           o.changed();
                       }
                       Notification::create("Performance preset aplicado", NotificationIcon::Success)->show();
                   }, ICON_FA_ROCKET);
        }
    }
}
