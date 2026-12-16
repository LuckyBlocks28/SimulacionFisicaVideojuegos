#pragma once
#include "ObjetoPinball.h"

class PelotaPinball:public ObjetoPinball
{
public:
	PelotaPinball(PxPhysics* physics, PxScene* scene, const PxTransform& pose, float radio = 0.8f): ObjetoPinball("pelota")
	{
		PxRigidDynamic* actor = physics->createRigidDynamic(pose);
		PxShape* forma = CreateShape(PxSphereGeometry(radio));
		actor->attachShape(*forma);
		PxRigidBodyExt::updateMassAndInertia(*actor, 1.0f);

		//Evitar que PhysX duerma la pelota mientras espera el disparo
		actor->setWakeCounter(10000.0f);

		// Activar CCD para que el muelle rápido nunca la atraviese sin empujarla
		actor->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
		actor->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, true);

		scene->addActor(*actor);

		RenderItem* ri = new RenderItem(forma, actor, Vector4(0.2f, 0.8f, 0.9f, 1.0f));
		_solido = new SolidoRigido(actor, ri, "pelota");
		_solido->getActor()->userData = this;
	}
};

