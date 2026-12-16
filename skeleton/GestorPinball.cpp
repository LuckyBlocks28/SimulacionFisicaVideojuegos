#include "GestorPinball.h"
GestorPinball::GestorPinball(PxPhysics* physics, PxScene* scene) : 
	_physics(physics), _scene(scene), _posSpawnPelota(Vector3(-8.0f, 1.5f, 0.0f)), _respawnearPelota(false)
{ }

GestorPinball::~GestorPinball()
{
	limpiar();
}

void GestorPinball::limpiar() {
	for (ObjetoPinball* obj : _objetos) {
		delete obj;
	}
	_objetos.clear();
	_respawnearPelota = false;
}

void GestorPinball::agregar(ObjetoPinball* obj)
{
	_objetos.push_back(obj);
}

void GestorPinball::solicitarRespawnPelota()
{
	_respawnearPelota = true;
}

void GestorPinball::update(float t) {
	for (auto it = _objetos.begin(); it != _objetos.end(); ) {
		(*it)->update(t);
		if ((*it)->debeEliminarse()) {
			delete* it;
			it = _objetos.erase(it);
		}
		else {
			++it;
		}
	}
	if (_respawnearPelota) {
		_respawnearPelota = false;
		agregar(new PelotaPinball(_physics, _scene, _posSpawnPelota));
	}
}
void GestorPinball::keyPress(unsigned char key)
{
	for (ObjetoPinball* obj : _objetos) {
		obj->keyPress(key);
	}
}

void GestorPinball::keyRelease(unsigned char key)
{
	for (ObjetoPinball* obj : _objetos) {
		obj->keyRelease(key);
	}
}
void GestorPinball::onCollision(PxActor* actor1, PxActor* actor2)
{
	if (!actor1 || !actor2) return;

	ObjetoPinball* obj1 = static_cast<ObjetoPinball*>(actor1->userData);
	ObjetoPinball* obj2 = static_cast<ObjetoPinball*>(actor2->userData);
	if (!obj1 || !obj2) return;

	obj1->onCollision(obj2);
	obj2->onCollision(obj1);
}
