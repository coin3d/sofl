/**************************************************************************\
* BSD 3-Clause License
 *
 * Copyright (c) 2025, Fabrizio Morciano
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#define protected public
#include "Inventor/Fl/widgets/FlNativePopupMenu.h"
#undef protected

#include <FL/Fl_Menu_Item.H>
#include <cstring>
#include <string>
#include <vector>

BOOST_AUTO_TEST_SUITE(TestFlNativePopupMenu)

BOOST_AUTO_TEST_CASE(itemsAreEnabledByDefault) {
    FlNativePopupMenu menu;
    const int root = menu.newMenu("root", 0);
    const int item = menu.newMenuItem("item");
    menu.addMenuItem(root, item);
    BOOST_CHECK(menu.getMenuItemEnabled(item));

    std::vector<Fl_Menu_Item> items;
    menu.build_fltk_menu(root, items);
    BOOST_REQUIRE_EQUAL(items.size(), 1u);
    BOOST_CHECK_EQUAL(std::strcmp(items[0].text, "item"), 0);
    BOOST_CHECK(items[0].active());

    menu.setMenuItemEnabled(item, FALSE);
    items.clear();
    menu.build_fltk_menu(root, items);
    BOOST_CHECK(!items[0].active());
}

BOOST_AUTO_TEST_CASE(markedItemsAreToggles) {
    FlNativePopupMenu menu;
    const int root = menu.newMenu("root", 0);
    const int item = menu.newMenuItem("item");
    menu.addMenuItem(root, item);
    menu.setMenuItemMarked(item, TRUE);
    BOOST_CHECK(menu.getMenuItemMarked(item));

    std::vector<Fl_Menu_Item> items;
    menu.build_fltk_menu(root, items);
    BOOST_CHECK(items[0].value() != 0);
}

BOOST_AUTO_TEST_CASE(separatorAfterSubmenu) {
    FlNativePopupMenu menu;
    const int root = menu.newMenu("root", 0);
    const int sub = menu.newMenu("sub");
    const int subitem = menu.newMenuItem("subitem");
    const int item = menu.newMenuItem("item");
    menu.addMenuItem(sub, subitem);
    menu.addMenu(root, sub);
    menu.addSeparator(root);
    menu.addMenuItem(root, item);

    std::vector<Fl_Menu_Item> items;
    menu.build_fltk_menu(root, items);
    // sub header, subitem, submenu terminator, item
    BOOST_REQUIRE_EQUAL(items.size(), 4u);
    BOOST_CHECK(items[0].submenu());
    BOOST_CHECK(items[0].flags & FL_MENU_DIVIDER);
    BOOST_CHECK(items[2].text == nullptr);
    BOOST_CHECK(!(items[2].flags & FL_MENU_DIVIDER));
    BOOST_CHECK_EQUAL(std::strcmp(items[3].text, "item"), 0);
}

BOOST_AUTO_TEST_CASE(radioGroupItems) {
    FlNativePopupMenu menu;
    const int root = menu.newMenu("root", 0);
    const int a = menu.newMenuItem("a");
    const int b = menu.newMenuItem("b");
    menu.addMenuItem(root, a);
    menu.addMenuItem(root, b);
    const int group = menu.newRadioGroup();
    menu.addRadioGroupItem(group, a);
    menu.addRadioGroupItem(group, b);
    menu.setMenuItemMarked(b, TRUE);

    std::vector<Fl_Menu_Item> items;
    menu.build_fltk_menu(root, items);
    BOOST_REQUIRE_EQUAL(items.size(), 2u);
    BOOST_CHECK(items[0].radio());
    BOOST_CHECK(items[1].radio());
    BOOST_CHECK(items[0].value() == 0);
    BOOST_CHECK(items[1].value() != 0);
}

// Building, changing and deleting a menu with its submenus: a detached
// submenu or item must be deleted too, an attached one only once.
BOOST_AUTO_TEST_CASE(popupMenuLifeCycle) {
    FlNativePopupMenu * menu = new FlNativePopupMenu;

    const int root = menu->newMenu("root", 0);
    const int sub = menu->newMenu("sub");
    const int sub2 = menu->newMenu("sub2");

    const int item1 = menu->newMenuItem("item1");
    const int item2 = menu->newMenuItem("item2");
    const int item3 = menu->newMenuItem("item3");

    // submenus appended and inserted at a position
    menu->addMenu(root, sub);
    menu->addMenu(root, sub2, 0);

    // separators appended (default position) and inserted
    menu->addMenuItem(root, item1);
    menu->addSeparator(root);
    menu->addSeparator(root, 1);
    menu->addMenuItem(sub, item2);
    menu->addMenuItem(sub2, item3);

    // items are not marked unless requested
    BOOST_CHECK(!menu->getMenuItemMarked(item1));
    menu->setMenuItemMarked(item1, TRUE);
    BOOST_CHECK(menu->getMenuItemMarked(item1));
    menu->setMenuItemMarked(item1, FALSE);
    BOOST_CHECK(!menu->getMenuItemMarked(item1));

    // enabling does not change the mark
    BOOST_CHECK(menu->getMenuItemEnabled(item2));
    menu->setMenuItemEnabled(item2, FALSE);
    BOOST_CHECK(!menu->getMenuItemEnabled(item2));
    BOOST_CHECK(!menu->getMenuItemMarked(item2));
    menu->setMenuItemEnabled(item2, TRUE);
    BOOST_CHECK(menu->getMenuItemEnabled(item2));

    // titles
    menu->setMenuItemTitle(item1, "first");
    BOOST_CHECK_EQUAL(std::string(menu->getMenuItemTitle(item1)), "first");
    menu->setMenuTitle(sub, "submenu");
    BOOST_CHECK_EQUAL(std::string(menu->getMenuTitle(sub)), "submenu");

    // detach and attach again
    menu->removeMenuItem(item1);
    menu->addMenuItem(root, item1);
    menu->removeMenu(sub2);
    menu->addMenu(root, sub2);
    // a detached submenu must be deleted too
    menu->removeMenu(sub);

    // must not double delete the attached submenus
    delete menu;
}

BOOST_AUTO_TEST_SUITE_END()
