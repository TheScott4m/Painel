#pragma once

#include <atomic>

namespace i18n {

enum class Lang : int {
    EN = 0,
    PT = 1,
    ES = 2,
    Count = 3
};

inline std::atomic<int>& LanguageStorage() {
    static std::atomic<int> g_lang{ static_cast<int>(Lang::EN) };
    return g_lang;
}

inline int GetLanguage() {
    int v = LanguageStorage().load(std::memory_order_relaxed);
    if (v < 0 || v >= static_cast<int>(Lang::Count)) return 0;
    return v;
}

inline void SetLanguage(int langIdx) {
    if (langIdx < 0 || langIdx >= static_cast<int>(Lang::Count)) langIdx = 0;
    LanguageStorage().store(langIdx, std::memory_order_relaxed);
}

inline const char* Tr(const char* en, const char* pt, const char* es) {
    switch (GetLanguage()) {
    case 1: return pt;
    case 2: return es;
    default: return en;
    }
}

enum class Key {

    CatAimbot = 0,
    TabLegitBot,
    TabVisuals,
    TabExploits,
    CatConfig,
    TabSettings,

    SubAimbot,
    SubAimMemory,
    SubChams,
    SubEsp,
    SubExploits,
    SubMisc,

    CardMisc,
    AimLegit,
    StatusActiveParen,
    AimNeck,
    NoRecoil,
    PrecisionAimRisk,
    PrecisionMemory,
    CardAimAssistance,
    Keybind,
    Delay,
    AimMode,
    Mode,
    LoadAssist,
    Enabled,

    OptEsp,
    OptMemory,
    OptHybrid,

    OptFull,
    OptFov,
    OptNearest,

    CardAimBotMemory,
    AimBot,
    VisCheck,
    FovCircle,
    Fov,
    Distance,
    CardSilentAim,
    SilentAim,
    MissChance,
    HeadTrick,

    OptSafeBoneSwap,
    OptHeadOnly,
    OptDynamic,

    CardVisuals,
    BtnChamsNormal,
    BtnChamsStream,

    CardEspOptions,
    Box,
    BoxStyle,
    OptCorner,
    HealthBar,
    SnapLines,
    Name,
    Skeleton,
    Weapon,
    VisibilityCheck,
    BugarF11,
    Watermark,

    CardEspCustom,
    BoxFilled,
    HpStyle,
    OptLeft,
    OptRight,
    OptTop,
    SnapPos,
    OptBottom,
    OptCrosshair,
    RenderDistance,
    Thickness,
    TextSize,
    BoxColor,
    LinesColor,

    CardSpinBot,
    SpinBot,
    AntiAim,
    Speed,
    Direction,
    OptRandom,
    Pitch,
    OptNormal,
    OptUp,
    OptDown,
    OptZero,

    CardSettings,
    Language,
    StreamMode,
    ActiveFunctions,
    StatusActiveConnected,
    StatusWaitingStart,
    StatusDisabled,
    BtnStartEsp,
    BtnCleaner,

    CardInfo,
    InfoName,
    InfoStatus,
    InfoConnected,
    InfoEnemies,
    InfoActive,
    InfoWorking,
    ValTrue,
    ValFalse,
    HotkeyDel,
    HotkeyF1,
    HotkeyF2,

    KeyNone,
    KeyLeftBtn,
    KeyRightBtn,
    KeyMiddleBtn,
    KeySpace,
    KeyFmt,

    HudEnemiesFmt,
    HudDangerFmt,

    LoginPrompt,
    LoginHint,
    LoginVerifying,
    LoginButton,

    _Count
};

inline const char* T(Key k) {
    struct Entry {
        const char* en;
        const char* pt;
        const char* es;
    };

    static constexpr Entry kTable[] = {

        { "Aimbot", "Aimbot", "Aimbot" },
        { "LegitBot", "LegitBot", "LegitBot" },
        { "Visuals", "Visuais", "Visuales" },
        { "Exploits", "Exploits", "Exploits" },
        { "Config", "Config", "Config" },
        { "Settings", "Configura\xC3\xA7\xC3\xB5\x65s", "Ajustes" },

        { "Aimbot", "Aimbot", "Aimbot" },
        { "AimMemory", "AimMemory", "AimMemory" },
        { "Chams", "Chams", "Chams" },
        { "Esp", "Esp", "Esp" },
        { "Exploits", "Exploits", "Exploits" },
        { "Misc", "Geral", "General" },

        { "Misc", "Geral", "General" },
        { "Aim Legit (Risk)", "Aim Legit (Risco)", "Aim Legit (Riesgo)" },
        { "(Active)", "(Ativo)", "(Activo)" },
        { "Aim Neck (Risk)", "Aim Neck (Risco)", "Aim Neck (Riesgo)" },
        { "No Recoil", "Sem Recuo", "Sin Retroceso" },
        { "Precision Aim - Risk", "Mira Precisa - Risco", "Punter\xC3\xAD\x61 Precisa - Riesgo" },
        { "Precision Memory", "Precis\xC3\xA3o Mem\xC3\xB3ria", "Precisi\xC3\xB3n Memoria" },
        { "Aim Assistance", "Assist\xC3\xAAncia de Mira", "Asistencia de Mira" },
        { "Keybind", "Tecla", "Tecla" },
        { "Delay", "Atraso", "Retraso" },
        { "Aim Mode", "Modo de Mira", "Modo de Mira" },
        { "Mode", "Modo", "Modo" },
        { "Load Assist", "Carregar Assist", "Cargar Asist." },
        { "Enabled", "Ativado", "Activado" },

        { "ESP", "ESP", "ESP" },
        { "Memory", "Mem\xC3\xB3ria", "Memoria" },
        { "Hybrid", "H\xC3\xAD\x62rido", "H\xC3\xAD\x62rido" },

        { "Full", "Completo", "Completo" },
        { "FOV", "FOV", "FOV" },
        { "Nearest", "Mais Pr\xC3\xB3ximo", "M\xC3\xA1s Cercano" },

        { "AimBot Memory", "AimBot Mem\xC3\xB3ria", "AimBot Memoria" },
        { "AimBot (Risk)", "AimBot (Risco)", "AimBot (Riesgo)" },
        { "Vis Check", "Checar Vis\xC3\xADvel", "Comprobar Vis." },
        { "FOV Circle", "C\xC3\xADrculo FOV", "C\xC3\xADrculo FOV" },
        { "FOV", "FOV", "FOV" },
        { "Distance", "Dist\xC3\xA2ncia", "Distancia" },
        { "Silent Aim (Risk)", "Silent Aim (Risco)", "Silent Aim (Riesgo)" },
        { "Silent Aim (Risk)", "Silent Aim (Risco)", "Silent Aim (Riesgo)" },
        { "Miss Chance", "Chance de Erro", "Prob. de Fallo" },
        { "Head Trick", "Truque Cabe\xC3\xA7\x61", "Truco Cabeza" },

        { "Safe (BoneSwap)", "Seguro (BoneSwap)", "Seguro (BoneSwap)" },
        { "Head Only", "S\xC3\xB3 Cabe\xC3\xA7\x61", "Solo Cabeza" },
        { "Dynamic", "Din\xC3\xA2mico", "Din\xC3\xA1mico" },

        { "Visuals", "Visuais", "Visuales" },
        { "Enable Chams Normal", "Ativar Chams Normal", "Activar Chams Normal" },
        { "Enable Chams Stream Mode", "Ativar Chams Modo Stream", "Activar Chams Modo Stream" },

        { "ESP Options", "Op\xC3\xA7\xC3\xB5\x65s de ESP", "Opciones de ESP" },
        { "Box", "Caixa", "Caja" },
        { "Box Style", "Estilo da Caixa", "Estilo de Caja" },
        { "Corner", "Cantos", "Esquinas" },
        { "Health Bar", "Barra de Vida", "Barra de Vida" },
        { "Snap Lines", "Linhas", "L\xC3\xADneas" },
        { "Name", "Nome", "Nombre" },
        { "Skeleton", "Esqueleto", "Esqueleto" },
        { "Weapon", "Arma", "Arma" },
        { "Visibility Check", "Checar Visibilidade", "Comprobar Visibilidad" },
        { "Bugar F11", "Bugar F11", "Bugar F11" },
        { "Watermark", "Marca d'\xC3\x81gua", "Marca de Agua" },

        { "ESP Custom", "ESP Personalizado", "ESP Personalizado" },
        { "Box Filled", "Caixa Preenchida", "Caja Rellena" },
        { "HP Style", "Estilo da Vida", "Estilo de Vida" },
        { "Left", "Esquerda", "Izquierda" },
        { "Right", "Direita", "Derecha" },
        { "Top", "Topo", "Arriba" },
        { "Snap Pos", "Posi\xC3\xA7\xC3\xA3o Linha", "Posici\xC3\xB3n L\xC3\xADnea" },
        { "Bottom", "Base", "Abajo" },
        { "Crosshair", "Mira", "Mira" },
        { "Render Distance", "Dist\xC3\xA2ncia M\xC3\xA1x.", "Distancia M\xC3\xA1x." },
        { "Thickness", "Espessura", "Grosor" },
        { "Text Size", "Tamanho Texto", "Tama\xC3\xB1o Texto" },
        { "Box Color", "Cor da Caixa", "Color de Caja" },
        { "Lines Color", "Cor das Linhas", "Color de L\xC3\xADneas" },

        { "SpinBot", "SpinBot", "SpinBot" },
        { "SpinBot", "SpinBot", "SpinBot" },
        { "Anti-Aim", "Anti-Aim", "Anti-Aim" },
        { "Speed", "Velocidade", "Velocidad" },
        { "Direction", "Dire\xC3\xA7\xC3\xA3o", "Direcci\xC3\xB3n" },
        { "Random", "Aleat\xC3\xB3rio", "Aleatorio" },
        { "Pitch", "Inclina\xC3\xA7\xC3\xA3o", "Inclinaci\xC3\xB3n" },
        { "Normal", "Normal", "Normal" },
        { "Up", "Cima", "Arriba" },
        { "Down", "Baixo", "Abajo" },
        { "Zero", "Zero", "Cero" },

        { "Settings", "Configura\xC3\xA7\xC3\xB5\x65s", "Ajustes" },
        { "Language", "Idioma", "Idioma" },
        { "Stream Mode", "Modo Stream", "Modo Stream" },
        { "Active Functions", "Fun\xC3\xA7\xC3\xB5\x65s Ativas", "Funciones Activas" },
        { "Active / Connected", "Ativo / Conectado", "Activo / Conectado" },
        { "Waiting for start...", "Aguardando iniciar...", "Esperando inicio..." },
        { "Disabled", "Desativado", "Desactivado" },
        { "Start ESP", "Iniciar ESP", "Iniciar ESP" },
        { "Cleaner", "Limpar Rastros", "Limpiador" },

        { "Info", "Informa\xC3\xA7\xC3\xB5\x65s", "Informaci\xC3\xB3n" },
        { "Name:      ", "Nome:      ", "Nombre:    " },
        { "Status:    ", "Estado:    ", "Estado:    " },
        { "Connected", "Conectado", "Conectado" },
        { "Enemies:   ", "Inimigos:  ", "Enemigos:  " },
        { "Active", "Ativo", "Activo" },
        { "Working:   ", "Operando:  ", "Activo:    " },
        { "true", "sim", "s\xC3\xAD" },
        { "false", "n\xC3\xA3o", "no" },
        { "Hotkey DEL: Exit", "Atalho DEL: Encerra", "Atajo DEL: Salir" },
        { "Hotkey F1: Panic", "Atalho F1: P\xC3\xA2nico", "Atajo F1: P\xC3\xA1nico" },
        { "Hotkey F2: Stream Mode", "Atalho F2: Modo Stream", "Atajo F2: Modo Stream" },

        { "None", "Nenhuma", "Ninguna" },
        { "Left Button", "Bot\xC3\xA3o Esq.", "Bot\xC3\xB3n Izq." },
        { "Right Button", "Bot\xC3\xA3o Dir.", "Bot\xC3\xB3n Der." },
        { "Middle Btn", "Bot\xC3\xA3o Meio", "Bot\xC3\xB3n Medio" },
        { "Space", "Espa\xC3\xA7o", "Espacio" },
        { "Key %d", "Tecla %d", "Tecla %d" },

        { "ENEMIES IN RANGE: %d  |  BOTS: %d", "INIMIGOS NO ALCANCE: %d  |  BOTS: %d", "ENEMIGOS EN RANGO: %d  |  BOTS: %d" },
        { "DANGER: ENEMY AT %.0f METERS!", "PERIGO: INIMIGO A %.0f METROS!", "\xC2\xA1PELIGRO: ENEMIGO A %.0f METROS!" },

        { "Enter your ID", "Digite seu ID", "Ingresa tu ID" },
        { "enter your id", "digite seu id", "ingresa tu id" },
        { "VERIFYING...", "VERIFICANDO...", "VERIFICANDO..." },
        { "Login", "Entrar", "Iniciar" }
    };

    static_assert(sizeof(kTable) / sizeof(kTable[0]) == static_cast<size_t>(Key::_Count), "i18n table mismatch");

    size_t idx = static_cast<size_t>(k);
    if (idx >= static_cast<size_t>(Key::_Count)) return "";
    switch (GetLanguage()) {
    case 1: return kTable[idx].pt;
    case 2: return kTable[idx].es;
    default: return kTable[idx].en;
    }
}

}
