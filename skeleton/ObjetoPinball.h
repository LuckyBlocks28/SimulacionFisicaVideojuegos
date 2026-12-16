#pragma once
#include <string>
#include <functional>
#include <PxPhysicsAPI.h>
#include "Practica5/SolidoRigido.h"
#include "Practica5/SistemaSolidoRigido.h"

using namespace physx;

class ObjetoPinball
{
public:
	ObjetoPinball(const std::string& tipo, SolidoRigido* solido = nullptr)
		: _tipo(tipo), _solido(solido), _actorInvisible(nullptr), _eliminar(false)
	{
		if (_solido && _solido->getActor()) {
			_solido->getActor()->userData = this;
		}
	}

	virtual ~ObjetoPinball() {
		// Si tiene un SolidoRigido, su destructor ya libera RenderItem y PxActor
		delete _solido;
		_solido = nullptr;

		// Si era un actor invisible sin SolidoRigido, lo liberamos nosotros
		if (_actorInvisible) {
			_actorInvisible->release();
			_actorInvisible = nullptr;
		}
	}

	virtual void update(float t) {
		if (_solido) _solido->actualizarVida(t);
	}

	virtual void keyPress(unsigned char key) {}
	virtual void keyRelease(unsigned char key) {}

	virtual void onCollision(ObjetoPinball* otro) {
		if (_alChocar) _alChocar(this, otro);
	}

	void setAlChocar(std::function<void(ObjetoPinball*, ObjetoPinball*)> callback) {
		_alChocar = callback;
	}

	inline const std::string& getTipo() const noexcept{ return _tipo; }
	inline SolidoRigido* getSolido() const noexcept { return _solido; }
	inline void marcarParaEliminar() noexcept { _eliminar = true; }
	inline bool debeEliminarse() const noexcept { return _eliminar || (_solido && _solido->debeMorir()); }

protected:

	void asignarActorInvisible(PxRigidActor* actor) {
		_actorInvisible = actor;
		if (_actorInvisible) _actorInvisible->userData = this;
	};

	std::string _tipo;
	SolidoRigido* _solido;
	PxRigidActor* _actorInvisible;
	bool _eliminar;
	std::function<void(ObjetoPinball*, ObjetoPinball*)> _alChocar;
};

