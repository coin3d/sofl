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


// Life cycle of SoFlComponent: own shell window, embedded components,
// close and visibility callbacks.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Fl/SoFl.h"
#include "Inventor/Fl/SoFlComponent.h"
#include "TestHold.h"

#include <Inventor/Fl/SoFlColorEditor.h>
#include <Inventor/Fl/SoFlMaterialEditor.h>
#include <Inventor/Fl/SoFlDirectionalLightEditor.h>
#include <Inventor/Fl/SoFlGraphEditor.h>
#include <Inventor/Fl/SoFlLightSliderSet.h>
#include <Inventor/Fl/SoFlMaterialList.h>
#include <Inventor/Fl/SoFlMaterialSliderSet.h>
#include <Inventor/Fl/SoFlPrintDialog.h>
#include <Inventor/Fl/SoFlSliderSet.h>
#include <Inventor/Fl/SoFlTransformSliderSet.h>
#include <Inventor/Fl/viewers/SoFlWalkViewer.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/Fl/viewers/SoFlExaminerViewer.h>
#include <Inventor/Fl/viewers/SoFlFlyViewer.h>
#include <Inventor/Fl/viewers/SoFlPlaneViewer.h>

#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Window.H>

// SoFl is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoFlComponent)

namespace {
    class MyComponent : public SoFlComponent {
    public:
        // make visible protected c'tor
        explicit MyComponent(Fl_Widget * const parent = nullptr,
                             const char * const name = nullptr,
                             const SbBool embed = TRUE)
            : SoFlComponent(parent, name, embed) {
        }

        using SoFlComponent::addVisibilityChangeCallback;
        using SoFlComponent::removeVisibilityChangeCallback;

        // give the component a base widget, as the real components do
        void build() {
            Fl_Widget * parent = this->getParentWidget();
            Fl_Group * current = Fl_Group::current();
            Fl_Group::current(nullptr);
            auto * w = new Fl_Window(0, 0, 100, 100);
            w->end();
            Fl_Group::current(current);
            if (parent) parent->as_group()->add(w);
            this->setBaseWidget(w);
        }

    protected:
        const char * getDefaultWidgetName() const override { return "MyComponent"; }
        const char * getDefaultTitle() const override { return "My Component"; }
        const char * getDefaultIconTitle() const override { return "My Icon"; }
    };

    void
    windowCloseCallback(void * user, SoFlComponent * /*component*/) {
        bool * value = static_cast<bool *>(user);
        BOOST_REQUIRE(value != nullptr);
        BOOST_CHECK(*value == false);
        *value = true;
    }

    void
    countCloseCallback(void * user, SoFlComponent *) {
        ++*static_cast<int *>(user);
    }

    // Runs the deferred deletions of Fl::delete_widget().
    void
    flush() {
        Fl::wait(0.01);
    }
}

// Deleting a component closes its own window: the close callback is
// invoked, as in the other SoGui toolkits.
BOOST_AUTO_TEST_CASE(shouldCallFinishCallback) {
    auto * component = new MyComponent;
    bool status = false;
    component->setWindowCloseCallback(windowCloseCallback, &status);
    delete component;
    BOOST_CHECK(status == true);
    flush();
}

// The window built by a component without parent can be deleted by the
// application before the component is deleted.
BOOST_AUTO_TEST_CASE(shouldNotDeleteShellDeletedByTheApplication) {
    auto * component = new MyComponent;
    component->build();
    int calls = 0;
    component->setWindowCloseCallback(countCloseCallback, &calls);

    Fl_Widget * shell = component->getParentWidget();
    BOOST_REQUIRE(shell != nullptr);
    delete shell;
    BOOST_CHECK_EQUAL(calls, 1);
    BOOST_CHECK(component->getParentWidget() == nullptr);
    BOOST_CHECK(component->getWidget() == nullptr);

    // must neither delete the window again nor call the callback again
    component->show();
    component->hide();
    delete component;
    BOOST_CHECK_EQUAL(calls, 1);
    flush();
}

// Deleting a child of the parent window is not closing the component.
BOOST_AUTO_TEST_CASE(shouldIgnoreDeletedChildren) {
    auto * component = new MyComponent;
    int calls = 0;
    component->setWindowCloseCallback(countCloseCallback, &calls);

    auto * child = new Fl_Window(0, 0, 10, 10);
    child->end();
    component->getParentWidget()->as_group()->add(child);
    delete child;
    BOOST_CHECK_EQUAL(calls, 0);

    delete component;
    BOOST_CHECK_EQUAL(calls, 1);
    flush();
}

// An embedded component must not leave its callback on a window of the
// application that outlives it.
BOOST_AUTO_TEST_CASE(shouldResetTheCallbackOfTheApplicationWindow) {
    auto * window = new Fl_Window(200, 100, "parent");
    window->end();
    auto * component = new MyComponent(window, nullptr, FALSE);
    component->build();
    int calls = 0;
    component->setWindowCloseCallback(countCloseCallback, &calls);
    BOOST_CHECK(window->user_data() != nullptr);
    delete component;
    BOOST_CHECK_EQUAL(calls, 0);

    // closing the window must not call the deleted component
    BOOST_CHECK(window->callback() == reinterpret_cast<Fl_Callback *>(Fl_Window::default_callback));
    BOOST_CHECK(window->user_data() == nullptr);
    window->do_callback();
    BOOST_CHECK_EQUAL(calls, 0);
    delete window;
}

// show() shows the window built by a component without parent.
BOOST_AUTO_TEST_CASE(shouldShowOwnShell) {
    auto * component = new MyComponent;
    component->build();
    component->setSize(SbVec2s(200, 100));
    component->show();
    BOOST_CHECK(component->getParentWidget()->as_window()->shown());
    BOOST_CHECK(component->getWidget()->visible());
    BOOST_CHECK(component->isVisible());
    holdForInspection();
    component->hide();
    BOOST_CHECK(!component->getParentWidget()->as_window()->shown());
    delete component;
    flush();
}

// The window built by the component gets the default title and icon
// title of the component; a window of the application keeps its own.
BOOST_AUTO_TEST_CASE(shouldTitleTheOwnShell) {
    auto * component = new MyComponent;
    component->build();
    BOOST_CHECK_EQUAL(std::string(component->getTitle()), "My Component");
    BOOST_CHECK_EQUAL(std::string(component->getIconTitle()), "My Icon");
    component->setTitle("Changed");
    BOOST_CHECK_EQUAL(std::string(component->getParentWidget()->label()), "Changed");
    delete component;
    flush();

    Fl_Window window(200, 100, "application");
    window.end();
    auto * embedded = new MyComponent(&window);
    embedded->build();
    BOOST_CHECK_EQUAL(std::string(window.label()), "application");
    delete embedded;
}

namespace {
    int visibleCalls[2] = { 0, 0 };
    SbBool lastVisibility = FALSE;

    void
    visibilityCallback(void * user, SbBool visible) {
        ++visibleCalls[*static_cast<int *>(user)];
        lastVisibility = visible;
    }
}

BOOST_AUTO_TEST_CASE(shouldInvokeAndRemoveVisibilityCallbacks) {
    auto * component = new MyComponent;
    component->build();
    int first = 0, second = 1;
    component->addVisibilityChangeCallback(visibilityCallback, &first);
    component->addVisibilityChangeCallback(visibilityCallback, &second);
    // removes the pair (function, user data), not the first match
    component->removeVisibilityChangeCallback(visibilityCallback, &second);

    component->show();
    BOOST_CHECK_EQUAL(visibleCalls[0], 1);
    BOOST_CHECK_EQUAL(visibleCalls[1], 0);
    BOOST_CHECK(lastVisibility == TRUE);

    component->hide();
    BOOST_CHECK_EQUAL(visibleCalls[0], 2);
    BOOST_CHECK(lastVisibility == FALSE);

    component->removeVisibilityChangeCallback(visibilityCallback, &first);
    component->show();
    BOOST_CHECK_EQUAL(visibleCalls[0], 2);
    delete component;
    flush();
}

BOOST_AUTO_TEST_CASE(shouldIgnoreSecondInit) {
    Fl_Widget * top = SoFl::getTopLevelWidget();
    int argc = 1;
    char name[] = "again";
    char * argv[] = { name, nullptr };
    BOOST_CHECK(SoFl::init(argc, argv, "again") == top);
    SoFl::init(static_cast<Fl_Window *>(nullptr));
    BOOST_CHECK(SoFl::getTopLevelWidget() == top);
}

// Any top-level window is a shell, also a subclass, and the shell of a
// subwindow is its top-level window.
BOOST_AUTO_TEST_CASE(shouldFindTheTopLevelWindowAsShell) {
    Fl_Double_Window dialog(200, 100, "dialog");
    Fl_Window inner(0, 0, 50, 50);
    Fl_Window innermost(0, 0, 10, 10);
    innermost.end();
    inner.end();
    dialog.end();
    BOOST_CHECK(SoFl::getShellWidget(&innermost) == &dialog);
    BOOST_CHECK(SoFl::getShellWidget(&dialog) == &dialog);
}

// The type system knows the components (isOfType() asserted for the
// classes that were not registered).
BOOST_AUTO_TEST_CASE(shouldRegisterTheComponentClasses) {
    const SoType component = SoFlComponent::getClassTypeId();
    BOOST_CHECK(component != SoType::badType());
    const SoType types[] = {
        SoFlGLWidget::getClassTypeId(),
        SoFlRenderArea::getClassTypeId(),
        SoFlViewer::getClassTypeId(),
        SoFlFullViewer::getClassTypeId(),
        SoFlExaminerViewer::getClassTypeId(),
        SoFlPlaneViewer::getClassTypeId(),
        SoFlFlyViewer::getClassTypeId(),
        SoFlWalkViewer::getClassTypeId(),
        SoFlColorEditor::getClassTypeId(),
        SoFlMaterialEditor::getClassTypeId(),
        SoFlDirectionalLightEditor::getClassTypeId(),
        SoFlMaterialList::getClassTypeId(),
        SoFlGraphEditor::getClassTypeId(),
        SoFlPrintDialog::getClassTypeId(),
        SoFlSliderSetBase::getClassTypeId(),
        SoFlSliderSet::getClassTypeId(),
        SoFlLightSliderSet::getClassTypeId(),
        SoFlMaterialSliderSet::getClassTypeId(),
        SoFlTransformSliderSet::getClassTypeId(),
    };
    for (const SoType & type : types) {
        BOOST_CHECK(type != SoType::badType());
        BOOST_CHECK(type.isDerivedFrom(component));
    }
}

BOOST_AUTO_TEST_SUITE_END()
