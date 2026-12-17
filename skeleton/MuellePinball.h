#pragma once
#include "ObjetoPinball.h"
#include <vector>

class MuellePinball : public ObjetoPinball {
public:
	MuellePinball(
		PxPhysics* physics,
		PxScene* scene,
		const PxTransform& poseInicial,
		float recorridoMax = 6.0f,
		float kMuelle = 140.0f,
		float amortiguacion = 6.0f,
		int numEsferas = 8
	);
	~MuellePinball() override;

	void keyPress(unsigned char key) override;
	void keyRelease(unsigned char key) override;
	void update(float t) override;
	void onCollision(ObjetoPinball* otro) override;

private:
	PxScene* _scene;
	PxRigidStatic* _anclaje;
	PxPrismaticJoint* _joint;

	PxVec3 _posReposo;
	PxVec3 _dirDisparo; // Apuntará hacia +Y (0, 1, 0)
	float _recorridoMax;
	float _kMuelle;
	float _amortiguacion;

	bool _cargando;

	PxRigidDynamic* _pelotaAImpulsar = nullptr;
	PxVec3 _velocidadPendiente = PxVec3(0.0f);

	// --- Esferas visuales del muelle (sin física) ---
	PxVec3 _posBaseVisual;
	int _numEsferas;
	std::vector<PxTransform*> _transformsEsferas;
	std::vector<RenderItem*> _itemsEsferas;
};