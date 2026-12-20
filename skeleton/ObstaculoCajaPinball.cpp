#include "ObstaculoCajaPinball.h"
ObstaculoCajaPinball::ObstaculoCajaPinball(PxPhysics* physics, PxScene* scene, const PxTransform& pose, const Vector3& mitades, const Vector4& color, const std::string& tipo):
	ObjetoPinball(tipo)
{
	_solido = SistemaSolidoRigido::crearCajaEstatica(physics, scene, pose, mitades, color);
	_solido->getActor()->userData = this;
}
void ObstaculoCajaPinball::onCollision(ObjetoPinball* otro)
{
	if (getTipo() == "suelo_inferior" && otro && otro->getTipo() == "pelota") {
		_pelotaAReiniciar = otro;
		_reiniciarPelota = true;
	}
}
void ObstaculoCajaPinball::update(float t)
{
	ObjetoPinball::update(t);

	if (_reiniciarPelota && _pelotaAReiniciar) {
		PxRigidDynamic* d = _pelotaAReiniciar->getSolido()->comprobarDinamico();
		if (d) {
			d->setGlobalPose(PxTransform(PxVec3(16.0f, 5.45f, 0.0f)));
			d->setLinearVelocity(PxVec3(0.0f, 0.0f, 0.0f));
			d->setAngularVelocity(PxVec3(0.0f, 0.0f, 0.0f));
			d->wakeUp();
		}
		if (_onPelotaPerdida) {
			_onPelotaPerdida();
		}
		_reiniciarPelota = false;
		_pelotaAReiniciar = nullptr;
	}
}