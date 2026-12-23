// Copyright 2022 Intel Corporation
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "scene/surface/geometry/Geometry.h"
#include "scene/surface/material/Material.h"

namespace anari_ospray {

struct Surface : public Object
{
  Surface(OSPRayGlobalState *s);
  ~Surface() override;

  void commitParameters() override;
  void finalize() override;
  void markFinalized() override;
  bool isValid() const override;

  const Geometry *geometry() const;
  const Material *material() const;
  // material is fully transparent: skip surface (no hit, depth, IDs)
  bool isFullyTransparent() const;

  OSPGeometricModel osprayModel() const;

 private:
  helium::ChangeObserverPtr<Geometry> m_geometry;
  helium::ChangeObserverPtr<Material> m_material;

  uint32_t m_id{-1u}; // objectId channel

  OSPGeometricModel m_osprayModel{nullptr};
};

} // namespace anari_ospray

OSPRAY_ANARI_TYPEFOR_SPECIALIZATION(anari_ospray::Surface *, ANARI_SURFACE);
