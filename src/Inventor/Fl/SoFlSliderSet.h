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

#ifndef SOFL_SOFLSLIDERSET_H
#define SOFL_SOFLSLIDERSET_H

// Slider set: one SoFlSlider for each value of the node, in groups, as
// SoXtSliderSet. The light, material and transform slider sets derive from
// it.

#include <Inventor/Fl/SoFlSliderSetBase.h>

class SoFlSlider;

// Reads (get) and writes (set) the value number "which" of a node.
typedef float SoFlSliderSetGetFunc(SoNode * node, int which);
typedef void SoFlSliderSetSetFunc(SoNode * node, int which, float value);

class SOFL_DLL_API SoFlSliderSet : public SoFlSliderSetBase {
  SOFL_OBJECT_ABSTRACT_HEADER(SoFlSliderSet, SoFlSliderSetBase);

public:
  virtual void setNode(SoNode * newNode);

  // The sliders for the current node, in order; findSlider() by title.
  int getNumSliders(void) const;
  SoFlSlider * getSlider(int index) const;
  SoFlSlider * findSlider(const char * title) const;

  // Rebuilds the sliders (a new node) and fits the window.
  void updateLayout(void);

protected:
  SoFlSliderSet(Fl_Widget * parent, const char * name, SbBool embed,
                SoNode * editNode);
  ~SoFlSliderSet();

  Fl_Widget * buildWidget(Fl_Widget * parent);

  // Called for each node: adds the groups and the sliders of the node.
  virtual void buildSliders(SoNode * node) = 0;
  void addGroup(const char * title);
  SoFlSlider * addSlider(const char * title, float minimum, float maximum,
                         SoFlSliderSetGetFunc * get, SoFlSliderSetSetFunc * set,
                         int which);

  virtual void nodeChanged(void);

private:
  class SoFlSliderSetP * pimpl;
  friend class SoFlSliderSetP;
};

#endif // !SOFL_SOFLSLIDERSET_H