module;

#include <tydra/>

export module mwc_usd;

import mwc_definition;
import mwc_vertex_model;

export namespace usd {}

export namespace mwc {
  template <geometry::vertex_component_c tp_vertex_component>
  constexpr auto usd_vertex_component_map() {}
}