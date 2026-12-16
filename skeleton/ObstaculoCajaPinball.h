#pragma once
#include "ObjetoPinball.h"


class ObstaculoCajaPinball :
    public ObjetoPinball
{
public:
	ObstaculoCajaPinball(PxPhysics* physics, PxScene* scene, const PxTransform& pose, const Vector3& mitades, const Vector4& color, const std::string& tipo = "pared")
		: ObjetoPinball(tipo)
	{
		_solido = SistemaSolidoRigido::crearCajaEstatica(physics, scene, pose, mitades, color);
		_solido->getActor()->userData = this;
	}
};

