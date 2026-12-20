#pragma once
#include "ObjetoPinball.h"


class ObstaculoCajaPinball :
    public ObjetoPinball
{
public:
	ObstaculoCajaPinball(PxPhysics* physics, PxScene* scene, const PxTransform& pose, const Vector3& mitades, const Vector4& color, const std::string& tipo = "pared");
	void onCollision(ObjetoPinball* otro);
	void update(float t);
	inline void setOnPelotaPerdida(std::function<void()> cb) { _onPelotaPerdida = cb; }
private:

	bool _reiniciarPelota = false;
	ObjetoPinball* _pelotaAReiniciar = nullptr;
	std::function<void()> _onPelotaPerdida = nullptr;
};

