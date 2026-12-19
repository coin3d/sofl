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

#ifndef SOFL_SOFLSLIDER_H
#define SOFL_SOFLSLIDER_H


// A slider with a title and a numeric field, as SoXtSlider: the rows of the
// slider sets (SoFlSliderSet).

#include <Inventor/SbBasic.h>
#include <Inventor/Fl/SoFlBasic.h>

class Fl_Window;

typedef void SoFlSliderCB(void * closure, const char * title, float value);

class SOFL_DLL_API SoFlSlider {
public:
  SoFlSlider(const char * const title = NULL);
  ~SoFlSlider();

  // The value: the callbacks are not invoked. A value out of the range
  // widens the range.
  void setValue(float value);
  float getValue(void) const;

  void setRange(float minimum, float maximum);
  void getRange(float & minimum, float & maximum) const;

  const char * getTitle(void) const;

  // The widgets: a group with the title label, the slider and the numeric
  // field.
  Fl_Window * buildWidget(Fl_Window * parent);
  Fl_Window * getWidget(void) const;

  // Called when the user changes the value.
  void addCallback(SoFlSliderCB * callback, void * closure = NULL);
  void removeCallback(SoFlSliderCB * callback, void * closure = NULL);

private:
  class SoFlSliderP * pimpl;
  SoFlSlider(const SoFlSlider &);
  SoFlSlider & operator=(const SoFlSlider &);
};

#endif // !SOFL_SOFLSLIDER_H