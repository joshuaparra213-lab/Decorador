#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

// Para cambiar o agregar decoraciones edita estas listas (nombre, ID del objeto)
struct Deco { const char* nombre; int id; };
static const Deco DECOS[] = {
    {"Barra grande", 15}, {"Barra media", 16}, {"Barra chica", 17},
    {"Espinas 1", 18}, {"Espinas 2", 19}, {"Espinas 3", 20}, {"Espinas 4", 21},
    {"Cadena larga", 41}, {"Cadena corta", 110},
    {"Engrane grande", 85}, {"Engrane medio", 86}, {"Engrane chico", 87},
    {"Nube 1", 129}, {"Nube 2", 130}, {"Nube 3", 131},
};
static const char* LADOS[] = {"Arriba", "Abajo", "Izquierda", "Derecha", "Centro"};
static const float ESCALAS[] = {0.5f, 0.75f, 1.f, 1.5f, 2.f};
static const int GIROS[] = {0, 90, 180, 270};
static const int COLORES[] = {0, 1, 2, 3, 4, 1010, 1011};
static const char* NOMBRES_COLOR[] = {"Normal", "Canal 1", "Canal 2", "Canal 3", "Canal 4", "Negro", "Blanco"};

static const char* CLAVES[] = {"deco", "lado", "escala", "giro", "color"};
static const char* TITULOS[] = {"Objeto", "Lado", "Escala", "Giro", "Color"};
static const int TOTALES[] = {15, 5, 5, 4, 7};

static int leer(int fila) {
    int v = Mod::get()->getSavedValue<int>(CLAVES[fila], fila == 2 ? 2 : 0);
    return (v >= 0 && v < TOTALES[fila]) ? v : 0;
}

class DecoPopup : public Popup {
protected:
    EditorUI* m_editor = nullptr;
    CCLabelBMFont* m_valores[5] = {};

    std::string texto(int fila) {
        int v = leer(fila);
        switch (fila) {
            case 0: return DECOS[v].nombre;
            case 1: return LADOS[v];
            case 2: return fmt::format("x{}", ESCALAS[v]);
            case 3: return fmt::format("{} grados", GIROS[v]);
            default: return NOMBRES_COLOR[v];
        }
    }

    void flecha(const char* simbolo, float x, float y, int tag) {
        auto spr = ButtonSprite::create(simbolo);
        spr->setScale(.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoPopup::onCambiar));
        btn->setTag(tag);
        btn->setPosition({x, y});
        m_buttonMenu->addChild(btn);
    }

    bool init(EditorUI* editor) {
        if (!Popup::init(340.f, 270.f)) return false;
        m_editor = editor;
        this->setTitle("Decorador");

        for (int i = 0; i < 5; i++) {
            float y = 215.f - i * 34.f;
            auto titulo = CCLabelBMFont::create(TITULOS[i], "goldFont.fnt");
            titulo->setScale(.5f);
            titulo->setPosition({50.f, y});
            m_mainLayer->addChild(titulo);

            m_valores[i] = CCLabelBMFont::create(texto(i).c_str(), "bigFont.fnt");
            m_valores[i]->setPosition({210.f, y});
            m_valores[i]->limitLabelWidth(130.f, .5f, .1f);
            m_mainLayer->addChild(m_valores[i]);

            flecha("<", 120.f, y, -(i + 1));
            flecha(">", 300.f, y, i + 1);
        }

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Aplicar"), this, menu_selector(DecoPopup::onAplicar));
        btn->setPosition({170.f, 32.f});
        m_buttonMenu->addChild(btn);
        return true;
    }

    void onCambiar(CCObject* sender) {
        int tag = static_cast<CCNode*>(sender)->getTag();
        int fila = std::abs(tag) - 1;
        int v = (leer(fila) + (tag > 0 ? 1 : -1) + TOTALES[fila]) % TOTALES[fila];
        Mod::get()->setSavedValue<int>(CLAVES[fila], v);
        m_valores[fila]->setString(texto(fila).c_str());
        m_valores[fila]->limitLabelWidth(130.f, .5f, .1f);
    }

    void onAplicar(CCObject*) {
        auto seleccion = m_editor->getSelectedObjects();
        if (!seleccion || seleccion->count() == 0) {
            Notification::create("Primero selecciona objetos")->show();
            return;
        }
        if (seleccion->count() > 500) {
            Notification::create("Selecciona 500 objetos o menos")->show();
            return;
        }

        int lado = leer(1);
        int color = COLORES[leer(4)];
        std::string datos;

        for (auto obj : CCArrayExt<GameObject*>(seleccion)) {
            float x = obj->getPositionX();
            float y = obj->getPositionY() - 90.f; // el formato del nivel empieza en el suelo
            if (lado == 0) y += 30.f;
            if (lado == 1) y -= 30.f;
            if (lado == 2) x -= 30.f;
            if (lado == 3) x += 30.f;

            datos += fmt::format("1,{},2,{},3,{},6,{},32,{}",
                DECOS[leer(0)].id, x, y, GIROS[leer(3)], ESCALAS[leer(2)]);
            if (color > 0) datos += fmt::format(",21,{}", color);
            datos += ";";
        }

        m_editor->m_editorLayer->createObjectsFromString(datos, false, false);
        Notification::create("Decoracion agregada")->show();
        this->onClose(nullptr);
    }

public:
    static DecoPopup* create(EditorUI* editor) {
        auto ret = new DecoPopup();
        if (ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        if (auto menu = this->getChildByID("undo-menu")) {
            auto spr = ButtonSprite::create("Deco");
            spr->setScale(.6f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoEditorUI::onDeco));
            btn->setID("deco-button"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onDeco(CCObject*) {
        DecoPopup::create(this)->show();
    }
};
