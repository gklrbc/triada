#include "main_menu.h"
#include "display.h"
#include "utils.h"
#include <globals.h>

// ---------------------------------------------------------------------------
// Main menu page slide
// ---------------------------------------------------------------------------
// The icon pages (vector icons, arrows, title) are rendered into two full-screen
// sprites in PSRAM: while a redirect target is set on the tft logger, every
// draw call of the menu item code lands in the sprite instead of the panel.
// The old page is then slid out horizontally while the new page slides in, so
// the main menu gets the same smooth motion as the list menus.
#if defined(HAS_SCREEN) && defined(USE_TFT_ESPI)
#define MAIN_MENU_SLIDE 1
static TFT_eSprite *mmOldPage = nullptr;
static TFT_eSprite *mmNewPage = nullptr;
static int mmPageW = 0, mmPageH = 0;
static const unsigned long MM_ANIM_MS = 180;

static bool mmEnsurePages(int w, int h) {
    if (!psramFound()) return false;
    if (!mmOldPage) {
        mmOldPage = new TFT_eSprite(tft.native());
        mmNewPage = new TFT_eSprite(tft.native());
        if (!mmOldPage || !mmNewPage) return false;
        mmOldPage->setColorDepth(16);
        mmNewPage->setColorDepth(16);
    }
    if (!mmOldPage || !mmNewPage) return false;
    if (mmOldPage->created() && mmNewPage->created() && mmPageW == w && mmPageH == h) return true;
    if (mmOldPage->created()) mmOldPage->deleteSprite();
    if (mmNewPage->created()) mmNewPage->deleteSprite();
    mmPageW = mmPageH = 0;
    if (mmOldPage->createSprite(w, h) == nullptr) return false;
    if (mmNewPage->createSprite(w, h) == nullptr) {
        mmOldPage->deleteSprite();
        return false;
    }
    mmPageW = w;
    mmPageH = h;
    return true;
}

// Renders the same content as MenuItemInterface::draw() (non-themed page,
// without the status bar) into `spr`.
static void mmComposePage(TFT_eSprite *spr, MenuItemInterface *item, float scale) {
    item->syncRotation();
    spr->setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    spr->setTextSize(FP);
    spr->setTextDatum(0);
    tft.setRedirect(spr);
    tft.fillRect(0, 27, tftWidth, tftHeight - 27, bruceConfig.bgColor);
    item->drawIcon(scale);
    item->drawArrows(scale);
    item->drawTitle(scale);
    // MenuItemInterface::draw() redraws the frame border via drawStatusBar();
    // do the same so the composed page matches the resting screen.
    if (bruceConfig.theme.border)
        tft.drawRoundRect(5, 5, tftWidth - 10, tftHeight - 10, 5, bruceConfig.priColor);
    tft.setRedirect(nullptr);
}

// Pushes one frame of the horizontal slide (content area only, below the status bar).
static void mmPushSlideFrame(int dir, int offset) {
    const int W = tftWidth;
    const int Hc = tftHeight - 27;
    if (dir >= 0) {
        // next: old page leaves to the left, new page enters from the right
        if (W - offset > 0) mmOldPage->pushSprite(0, 27, offset, 27, W - offset, Hc);
        if (offset > 0) mmNewPage->pushSprite(W - offset, 27, 0, 27, offset, Hc);
    } else {
        // previous: old page leaves to the right, new page enters from the left
        if (W - offset > 0) mmOldPage->pushSprite(offset, 27, 0, 27, W - offset, Hc);
        if (offset > 0) mmNewPage->pushSprite(0, 27, W - offset, 27, offset, Hc);
    }
}

// Returns true when the slide has been shown; the caller then only records the
// new item. Returns false when the page should be drawn the regular way.
static bool mmAnimateSlide(MenuItemInterface *from, MenuItemInterface *to, float scale, int dir) {
    if (tftWidth < 32 || tftHeight <= 30) return false;
    if (!mmEnsurePages(tftWidth, tftHeight)) return false;
    mmComposePage(mmOldPage, from, scale);
    mmComposePage(mmNewPage, to, scale);

    unsigned long start = millis();
    int lastOffset = -1;
    while (true) {
        float t = (float)(millis() - start) / (float)MM_ANIM_MS;
        if (t >= 1.0f) break;
        float f = 1.0f - t;
        float q = 1.0f - f * f * f; // ease-out cubic
        int offset = (int)lroundf(q * (float)tftWidth);
        if (offset > 0 && offset != lastOffset) {
            mmPushSlideFrame(dir, offset);
            lastOffset = offset;
        }
        vTaskDelay(1);
    }
    // Final frame: the complete new page (pushes rows 27..tftHeight-1 only).
    mmNewPage->pushSprite(0, 27, 0, 27, tftWidth, tftHeight - 27);
    return true;
}
#endif

// Render callback for the main menu options.
bool MainMenu::renderItem(void *menuItem, bool shouldRender) {
    if (!shouldRender) return false;
    MenuItemInterface *item = static_cast<MenuItemInterface *>(menuItem);
    float scale = float((float)tftWidth / (float)240);
    if (bruceConfigPins.rotation & 0b01) scale = float((float)tftHeight / (float)135);
    MainMenu *self = &mainMenu;
    MenuItemInterface *prev = self->_drawnItem;

    bool animated = false;
#ifdef MAIN_MENU_SLIDE
    if (bruceConfig.uiAnimations && !isWebUIActive && prev != nullptr && prev != item && !prev->checkTheme() &&
        !item->checkTheme()) {
        // Slide direction from the order of the (filtered) main menu options
        int dir = 1;
        int oldIdx = -1, newIdx = -1;
        int n = (int)options.size();
        for (int k = 0; k < n; k++) {
            if (options[k].hoverPointer == prev) oldIdx = k;
            if (options[k].hoverPointer == item) newIdx = k;
        }
        if (oldIdx >= 0 && newIdx >= 0 && n > 1) {
            if (newIdx == (oldIdx + 1) % n) dir = 1;
            else if (oldIdx == (newIdx + 1) % n) dir = -1;
            else dir = (newIdx > oldIdx) ? 1 : -1;
        }
        animated = mmAnimateSlide(prev, item, scale, dir);
    }
#endif

    if (!animated) {
        drawMainBorder(false);
        item->draw(scale);
#if defined(HAS_TOUCH)
        TouchFooter();
#endif
    }
    self->_drawnItem = item;
    return true;
}

MainMenu::MainMenu() {
    _menuItems = {
        &wifiMenu,
        &bleMenu,
        &rfMenu,
        &nrf24Menu,
#if !defined(LITE_VERSION)
        &loraMenu,
#endif
#if defined(FM_SI4713) && !defined(LITE_VERSION)
        &fmMenu,
#endif
        &irMenu,
#if !defined(LITE_VERSION)
        &ethernetMenu,
#endif
        &gpsMenu,
        &rfidMenu,
        &fileMenu,
#if !defined(LITE_VERSION) && !defined(DISABLE_INTERPRETER)
        &scriptsMenu,
#endif
        &clockMenu,
        &othersMenu,
        &configMenu,
    };

    _totalItems = _menuItems.size();
}

MainMenu::~MainMenu() {}

void MainMenu::begin(void) {
    returnToMenu = false;
    options = {};

    std::vector<String> l = bruceConfig.disabledMenus;
    for (int i = 0; i < _totalItems; i++) {
        String itemName = _menuItems[i]->getName();
        if (find(l.begin(), l.end(), itemName) == l.end()) { // If menu item is not disabled
            options.push_back(
                {// selected lambda
                 _menuItems[i]->getName(),
                 [this, i]() { _menuItems[i]->optionsMenu(); },
                 false,      // selected = false
                 renderItem, // render callback (animated page slide)
                 _menuItems[i]
                }
            );
        }
    }
    _currentIndex = loopOptions(options, MENU_TYPE_MAIN, "Main Menu", _currentIndex);
};

/*********************************************************************
**  Function: hideAppsMenu
**  Menu to Hide or show menus
**********************************************************************/

void MainMenu::hideAppsMenu() {
    auto items = this->getItems();
RESTART: // using gotos to avoid stackoverflow after many choices
    options.clear();
    for (auto item : items) {
        String label = item->getName();
        std::vector<String> l = bruceConfig.disabledMenus;
        bool enabled = find(l.begin(), l.end(), label) == l.end();
        options.push_back({label, [this, label]() { bruceConfig.addDisabledMenu(label); }, enabled});
    }
    options.push_back({"Show All", [=]() { bruceConfig.disabledMenus.clear(); }, true});
    addOptionToMainMenu();
    loopOptions(options);
    bruceConfig.saveFile();
    if (!returnToMenu) goto RESTART;
}
