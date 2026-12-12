/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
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

#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/SoFlMaterialList.h"

#include <Inventor/SbColor.h>
#include <Inventor/nodes/SoMaterial.h>

#include <FL/Fl_Browser.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Window.H>

#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>
#ifdef _WIN32
#include <direct.h>
#include <process.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "TestHold.h"
#include "TestWidgets.h"

// SoFl is initialized once, in TestSuiteMain.cpp.

using namespace testwidgets;

namespace {

#ifdef _WIN32
int makeDir(const std::string & path) { return _mkdir(path.c_str()); }
int removeDir(const std::string & path) { return _rmdir(path.c_str()); }
int processId() { return _getpid(); }
#else
int makeDir(const std::string & path) { return mkdir(path.c_str(), 0700); }
int removeDir(const std::string & path) { return rmdir(path.c_str()); }
int processId() { return static_cast<int>(getpid()); }
#endif

// A directory of palettes, in the working directory of the test, removed
// at the end of the test:
//   <root>/materials/metals/{gold,copper}
//   <root>/materials/plastics/red      (its material is not the root node)
//   <root>/materials/plastics/broken   (no material in it)
struct PaletteDirectory {
    std::string root;
    std::set<std::string> files;

    PaletteDirectory() {
        root = "sofl-materials-" + std::to_string(processId());
        BOOST_REQUIRE_EQUAL(makeDir(root), 0);
        makeDir(root + "/materials");
        makeDir(root + "/materials/metals");
        makeDir(root + "/materials/plastics");
        write("metals/gold", "Material { diffuseColor 1 0.8 0 shininess 0.9 }");
        write("metals/copper", "Material { diffuseColor 0.7 0.3 0.2 }");
        write("plastics/red",
              "Separator { BaseColor { rgb 0 0 1 } Material { diffuseColor 1 0 0 } }");
        write("plastics/broken", "Separator { }");
    }
    ~PaletteDirectory() {
        for (const std::string & f : files) std::remove(f.c_str());
        removeDir(root + "/materials/metals");
        removeDir(root + "/materials/plastics");
        removeDir(root + "/materials");
        removeDir(root);
    }
    void write(const char * name, const char * scene) {
        const std::string path = root + "/materials/" + name;
        FILE * f = std::fopen(path.c_str(), "w");
        BOOST_REQUIRE(f != NULL);
        std::fprintf(f, "#Inventor V2.1 ascii\n\n%s\n", scene);
        std::fclose(f);
        files.insert(path);
    }
};

struct Selection {
    int calls = 0;
    SbColor diffuse = SbColor(-1, -1, -1);
    float shininess = -1.0f;
};

void
selectedCB(void * closure, const SoMaterial * material) {
    Selection * s = static_cast<Selection *>(closure);
    s->calls++;
    s->diffuse = material->diffuseColor[0];
    s->shininess = material->shininess[0];
}

template <class T>
T *
find(SoFlMaterialList * list) {
    T * w = findWidget<T>(list->getBaseWidget(), NULL);
    BOOST_REQUIRE(w != NULL);
    return w;
}

// the names in the palette choice / in the list
std::set<std::string>
choiceItems(Fl_Choice * choice) {
    std::set<std::string> names;
    for (int i = 0; i < choice->size() - 1; i++)
        if (choice->text(i)) names.insert(choice->text(i));
    return names;
}

std::set<std::string>
listItems(Fl_Browser * list) {
    std::set<std::string> names;
    for (int i = 1; i <= list->size(); i++) names.insert(list->text(i));
    return names;
}

// the texts of the list, in order
std::vector<std::string>
listTexts(Fl_Browser * list) {
    std::vector<std::string> out;
    for (int i = 1; i <= list->size(); i++) out.push_back(list->text(i));
    return out;
}

// the user picks the palette / the material called name
void
choosePalette(Fl_Choice * choice, const char * name) {
    const int i = choice->find_index(name);
    BOOST_REQUIRE(i >= 0);
    choice->value(i);
    choice->do_callback();
}

void
selectMaterial(Fl_Browser * list, const char * name) {
    for (int i = 1; i <= list->size(); i++) {
        if (std::string(list->text(i)) == name) {
            list->value(i);
            list->do_callback();
            return;
        }
    }
    BOOST_FAIL(std::string("no material ") + name);
}

} // namespace

BOOST_AUTO_TEST_SUITE(TestSoFlMaterialList);

// Without a directory: the built-in palettes, the first one shown.
BOOST_AUTO_TEST_CASE(shouldListTheBuiltinPalettes) {
    SoFlMaterialList * list = new SoFlMaterialList;
    BOOST_REQUIRE(list->getBaseWidget() != NULL);
    BOOST_CHECK(list->isOfType(SoFlComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(std::string(list->getTitle()), "Material List");
    Fl_Choice * palettes = find<Fl_Choice>(list);
    Fl_Browser * materials = find<Fl_Browser>(list);
    BOOST_CHECK_GT(palettes->size() - 1, 1);
    BOOST_CHECK_EQUAL(palettes->value(), 0);
    BOOST_CHECK_GT(materials->size(), 0);
    list->show();
    processEvents();
    BOOST_CHECK(list->isVisible());
    holdForInspection();
    delete list;
}

// Choosing a palette refills the list; the selection reads from it.
BOOST_AUTO_TEST_CASE(shouldRefillListWhenPaletteChanges) {
    SoFlMaterialList * list = new SoFlMaterialList;
    Selection selection;
    list->addCallback(selectedCB, &selection);
    Fl_Choice * palettes = find<Fl_Choice>(list);
    Fl_Browser * materials = find<Fl_Browser>(list);
    BOOST_REQUIRE_GT(palettes->size() - 1, 1);
    const std::vector<std::string> palette0 = listTexts(materials);
    materials->value(1);
    materials->do_callback();
    const SbColor diffuse0 = selection.diffuse;

    palettes->value(1);
    palettes->do_callback();
    const std::vector<std::string> palette1 = listTexts(materials);
    BOOST_CHECK(!palette1.empty());
    BOOST_CHECK(palette1 != palette0);
    materials->value(1);
    materials->do_callback();
    BOOST_CHECK_EQUAL(selection.calls, 2);
    BOOST_CHECK(selection.diffuse != diffuse0);

    palettes->value(0);
    palettes->do_callback();
    BOOST_CHECK(listTexts(materials) == palette0);
    delete list;
}

// A file without a material: a warning, no callback.
BOOST_AUTO_TEST_CASE(shouldIgnoreFilesWithoutMaterial) {
    PaletteDirectory dir;
    SoFlMaterialList * list = new SoFlMaterialList(NULL, NULL, TRUE, dir.root.c_str());
    Selection selection;
    list->addCallback(selectedCB, &selection);
    choosePalette(find<Fl_Choice>(list), "plastics");
    selectMaterial(find<Fl_Browser>(list), "broken");
    BOOST_CHECK_EQUAL(selection.calls, 0);
    delete list;
}

// Embedded in a window of the application, closed by the user before
// the component is deleted.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    Fl_Window * window = new Fl_Window(250, 350, "Material list");
    window->end();
    SoFlMaterialList * list = new SoFlMaterialList(window);
    BOOST_CHECK(!list->isTopLevelShell());
    Selection selection;
    list->addCallback(selectedCB, &selection);
    window->show();
    list->show();
    processEvents();
    Fl_Browser * materials = find<Fl_Browser>(list);
    materials->value(1);
    materials->do_callback();
    BOOST_CHECK_EQUAL(selection.calls, 1);

    // the user closes the window: the application deletes it
    delete window;
    processEvents();
    BOOST_CHECK(list->getBaseWidget() == NULL);
    delete list;
}

// The palettes are the subdirectories of <dir>/materials, the materials
// the files in them.
BOOST_AUTO_TEST_CASE(shouldListPalettesOfDirectory) {
    PaletteDirectory dir;
    SoFlMaterialList * list = new SoFlMaterialList(NULL, NULL, TRUE, dir.root.c_str());
    Fl_Choice * palettes = find<Fl_Choice>(list);
    BOOST_CHECK(choiceItems(palettes) == (std::set<std::string>{"metals", "plastics"}));
    choosePalette(palettes, "metals");
    Fl_Browser * materials = find<Fl_Browser>(list);
    BOOST_CHECK(listItems(materials) == (std::set<std::string>{"gold", "copper"}));
    choosePalette(palettes, "plastics");
    BOOST_CHECK(listItems(materials) == (std::set<std::string>{"red", "broken"}));
    delete list;
}

// Selecting a material reads it and invokes the callbacks with it (the
// first material of the file, also when it is not the root node).
BOOST_AUTO_TEST_CASE(shouldInvokeCallbacksWithSelectedMaterial) {
    PaletteDirectory dir;
    SoFlMaterialList * list = new SoFlMaterialList(NULL, NULL, TRUE, dir.root.c_str());
    Selection selection;
    list->addCallback(selectedCB, &selection);
    Fl_Choice * palettes = find<Fl_Choice>(list);
    Fl_Browser * materials = find<Fl_Browser>(list);

    choosePalette(palettes, "metals");
    selectMaterial(materials, "gold");
    BOOST_CHECK_EQUAL(selection.calls, 1);
    BOOST_CHECK(sameColor(selection.diffuse, SbColor(1, 0.8f, 0)));
    BOOST_CHECK_CLOSE(selection.shininess, 0.9f, 1e-3);

    choosePalette(palettes, "plastics");
    selectMaterial(materials, "red");
    BOOST_CHECK_EQUAL(selection.calls, 2);
    BOOST_CHECK(sameColor(selection.diffuse, SbColor(1, 0, 0)));

    // a file without material: a warning, no callback
    selectMaterial(materials, "broken");
    BOOST_CHECK_EQUAL(selection.calls, 2);

    list->removeCallback(selectedCB, &selection);
    selectMaterial(materials, "red");
    BOOST_CHECK_EQUAL(selection.calls, 2);
    delete list;
}

// Without palettes on disk the built-in materials are used.
BOOST_AUTO_TEST_CASE(shouldFallBackOnBuiltinMaterials) {
    SoFlMaterialList * list =
        new SoFlMaterialList(NULL, NULL, TRUE, "/nonexistent-sofl-materials");
    Selection selection;
    list->addCallback(selectedCB, &selection);
    Fl_Choice * palettes = find<Fl_Choice>(list);
    Fl_Browser * materials = find<Fl_Browser>(list);
    BOOST_CHECK_GT(palettes->size() - 1, 0);
    BOOST_REQUIRE_GT(materials->size(), 0);
    materials->value(1);
    materials->do_callback();
    BOOST_CHECK_EQUAL(selection.calls, 1);
    delete list;
}

// Embedded: the palette control and the list are inside the base widget,
// a subwindow of the application window, which leaves it when deleted.
BOOST_AUTO_TEST_CASE(shouldEmbedInApplicationWindow) {
    PaletteDirectory dir;
    Fl_Window * window = new Fl_Window(300, 400);
    window->end();
    SoFlMaterialList * list = new SoFlMaterialList(window, NULL, TRUE, dir.root.c_str());
    Fl_Window * panel = list->getBaseWidget();
    BOOST_REQUIRE(panel != NULL);
    BOOST_CHECK(panel->parent() == window);
    BOOST_CHECK(findWidget<Fl_Choice>(panel, NULL) != NULL);
    BOOST_CHECK(findWidget<Fl_Browser>(panel, NULL) != NULL);
    // the application's current group is left as it was
    BOOST_CHECK(Fl_Group::current() == NULL);
    delete list;
    BOOST_CHECK_EQUAL(window->children(), 0);
    delete window;
}

BOOST_AUTO_TEST_SUITE_END()
