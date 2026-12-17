#include "TyphoonForceEmissor.h"

TyphoonForceEmissor::TyphoonForceEmissor(Vector3D<float> pos, Vector3D<float> dir, Geometry* g, float K, float k1, float k2, bool active) :
	AirForceEmissor(pos, dir, g, Vector3D<float>(0.0f, 0.0f, 0.0f), k1, k2, active), m_K(K)
{
}

Vector3D<float> TyphoonForceEmissor::getWindVelocityAt(const Vector3D<float>& particlePos) const
{
	// 1. Transformar la posición de la partícula al espacio LOCAL (donde el eje del tornado siempre es +Y)
	Vector3D<float> localPos = particlePos;
	if (m_geom) {
		m_geom->rotatePoint(localPos, m_direction, Vector3D<float>(0.0f, 1.0f, 0.0f), m_position);
	}

	float dx = localPos.getX() - m_position.getX();
	float dy = localPos.getY() - m_position.getY();
	float dz = localPos.getZ() - m_position.getZ();

	// 2. Tu lógica ORIGINAL exacta (en espacio local vertical +Y)
	float targetRadius = 3.0f + (dy * 0.18f);
	float currentRadius = std::sqrt(dx * dx + dz * dz);

	float radialPull = 0.0f;
	if (currentRadius > 0.001f) {
		radialPull = (targetRadius - currentRadius) * 1.5f;
	}

	float dirX = (currentRadius > 0.001f) ? (dx / currentRadius) : 0.0f;
	float dirZ = (currentRadius > 0.001f) ? (dz / currentRadius) : 0.0f;

	float swirlSpeed = 25.0f;
	float tangX = -dirZ * swirlSpeed;
	float tangZ = dirX * swirlSpeed;

	float upSpeed = max(0.0f, (50.0f - dy) * 0.35f);

	Vector3D<float> whirlwindVel(
		tangX + (dirX * radialPull),
		upSpeed,
		tangZ + (dirZ * radialPull)
	);

	// 3. Rotar el vector de velocidad desde +Y hasta la orientación real m_direction
	if (m_geom) {
		m_geom->rotatePoint(whirlwindVel, Vector3D<float>(0.0f, 1.0f, 0.0f), m_direction, Vector3D<float>(0.0f, 0.0f, 0.0f));
	}

	return whirlwindVel * m_K;
}