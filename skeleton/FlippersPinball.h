#pragma once
#include "ObjetoPinball.h"
class FlippersPinball :
    public ObjetoPinball
{
public:

	FlippersPinball(PxPhysics* physics,PxScene* scene,const PxTransform& posePivote,bool esIzquierdo,unsigned char teclaActivacion,float longitud = 3.5f);
	~FlippersPinball() override;

	void keyPress(unsigned char key) override;
	void keyRelease(unsigned char key) override;
	void update(float t) override;
	void onCollision(ObjetoPinball* otro) override;

private:
	PxRigidStatic* _pivote;
	PxRevoluteJoint* _joint;

	bool _esIzquierdo;
	unsigned char _tecla;
	bool _activado;
	float _longitud;

	PxRigidDynamic* _pelotaAImpulsar = nullptr;
	PxVec3 _velocidadPendiente = PxVec3(0.0f);
};

