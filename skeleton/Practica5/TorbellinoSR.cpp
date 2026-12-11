#include "TorbellinoSR.h"

TorbellinoSR::TorbellinoSR(Vector3 centro, float intensidad)
{
	_centro = centro;
	_intensidad = intensidad;
}

void TorbellinoSR::updateForce(SolidoRigido* solido)
{
	PxRigidDynamic* d = solido->comprobarDinamico();
	if (!d) return;

	Vector3 pos = d->getGlobalPose().p;
	Vector3 diff = pos - _centro;

	float distXZ = sqrtf(diff.x * diff.x + diff.z * diff.z);

	Vector3 velTorbellino(-diff.z, 1.5f, diff.x);
	if (distXZ > 0.0f) {
		velTorbellino.normalize();
	}

	float factor = _intensidad / (1.0f + distXZ * 0.2f);
	Vector3 velAire = velTorbellino * factor;

	const float k = 5.0f;
	Vector3 fuerza = k * (velAire - d->getLinearVelocity());

	d->addForce(fuerza);
}
