// Copyright 2022 Intel Corporation
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "Object.h"
#include "sampler/Sampler.h"

namespace anari_ospray {

struct Material : public Object
{
  Material(OSPRayGlobalState *s, const char *osptype);
  ~Material() override;

  static Material *createInstance(
      std::string_view subtype, OSPRayGlobalState *s);

  float3 color() const;
  Attribute colorAttribute() const;
  const Sampler *colorSampler() const;
  Attribute texcoordAttribute() const;

  OSPMaterial osprayMaterial() const;

  // opacity factor: constant opacity, or 1 if mapped (OSPRay: factor * map)
  float constantOpacity() const;
  // constant opacity 0: surface contributes nothing (no hit, depth, IDs)
  bool isFullyTransparent() const;

 protected:
  // read 'opacity' and 'alphaMode' ("opaque" overrides any opacity)
  void commitOpacityParameters();
  // bind sampler texture + input transform to map slot, or clear if null/invalid
  static void setSamplerMap(
      OSPMaterial om, const char *mapName, const Sampler *s);
  static bool isMapped(const Sampler *s);

  float3 m_color{1.f, 1.f, 1.f};
  Attribute m_colorAttribute{Attribute::NONE};
  Attribute m_texcoordAttribute{Attribute::NONE};
  helium::ChangeObserverPtr<Sampler> m_colorSampler;
  float m_opacity{1.f};
  helium::ChangeObserverPtr<Sampler> m_opacitySampler;

  OSPMaterial m_osprayMaterial{nullptr};
};

// Inlined definitions ////////////////////////////////////////////////////////

inline float3 Material::color() const
{
  return m_color;
}

inline Attribute Material::colorAttribute() const
{
  return m_colorAttribute;
}

inline Attribute Material::texcoordAttribute() const
{
  return m_texcoordAttribute;
}

inline const Sampler *Material::colorSampler() const
{
  return m_colorSampler.get();
}

inline bool Material::isMapped(const Sampler *s)
{
  return s && s->isValid();
}

inline float Material::constantOpacity() const
{
  return isMapped(m_opacitySampler.get()) ? 1.f : m_opacity;
}

inline bool Material::isFullyTransparent() const
{
  return constantOpacity() <= 0.f;
}

} // namespace anari_ospray

OSPRAY_ANARI_TYPEFOR_SPECIALIZATION(anari_ospray::Material *, ANARI_MATERIAL);
