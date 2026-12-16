#include "FlippersPinball.h"

FlippersPinball::FlippersPinball(PxPhysics* physics, PxScene* scene, const PxTransform& posePivote, bool esIzquierdo, unsigned char teclaActivacion, float longitud)
	: ObjetoPinball("flipper"),
	_esIzquierdo(esIzquierdo),_tecla(teclaActivacion),_activado(false),_longitud(longitud)
{
	//Anclaje fijo en el punto exacto donde gira la pala
	_pivote = physics->createRigidStatic(posePivote);
	scene->addActor(*_pivote);
	//Calculamos el centro de la caja para que el pivote quede en un extremo
	float signo = _esIzquierdo ? 1.0f : -1.0f;
	float semilongitud = _longitud * 0.5f;
	PxTransform posePala(posePivote.p + PxVec3(signo * semilongitud, 0.0f, 0.0f), posePivote.q);

	_solido = SistemaSolidoRigido::crearCajaDinamica(
		physics, scene, posePala,
		Vector3(semilongitud, 0.35f, 0.8f),
		2.0f,
		Vector4(0.95f, 0.25f, 0.25f, 1.0f)
	);
	_solido->getActor()->userData = this;

	PxRigidDynamic* actorPala = _solido->comprobarDinamico();
	actorPala->setWakeCounter(10000.0f);
	actorPala->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);

	// Configurar PxRevoluteJoint para girar alrededor del eje Z mundial
	// En PhysX, el RevoluteJoint gira por defecto sobre su eje X local.
	// Rotando -90 grados (-PxHalfPi) alrededor de Y, su eje X local apunta hacia +Z mundial.
	PxTransform frameEjeZ(PxVec3(0.0f), PxQuat(-PxHalfPi, PxVec3(0.0f, 1.0f, 0.0f)));
	PxTransform localActor(PxVec3(-signo * semilongitud, 0.0f, 0.0f), PxQuat(-PxHalfPi, PxVec3(0.0f, 1.0f, 0.0f)));

	_joint = PxRevoluteJointCreate(*physics, _pivote, frameEjeZ, actorPala, localActor);

	//Límites angulares : de - 30°(reposo caída) a + 35°(golpe arriba)	
	float anguloInf = -PxPi / 6.0f; // -30 grados
	float anguloSup = PxPi / 5.0f; // +36 grados

	if (_esIzquierdo) {
		_joint->setLimit(PxJointAngularLimitPair(anguloInf, anguloSup));
	}
	else {
		// En la pala derecha el sentido de giro positivo/negativo se invierte
		_joint->setLimit(PxJointAngularLimitPair(-anguloSup, -anguloInf));
	}
	_joint->setRevoluteJointFlag(PxRevoluteJointFlag::eLIMIT_ENABLED, true);

	//Activar el motor del joint con fuerza alta para vencer el peso de la bola
	_joint->setDriveForceLimit(10000.0f);
	_joint->setRevoluteJointFlag(PxRevoluteJointFlag::eDRIVE_ENABLED, true);
}

FlippersPinball::~FlippersPinball()
{
	if (_joint) { _joint->release(); _joint = nullptr; }
	if (_pivote) { _pivote->release(); _pivote = nullptr; }
}

void FlippersPinball::keyPress(unsigned char key)
{
	if (key == _tecla || toupper(key) == _tecla) {
		_activado = true;
	}
}

void FlippersPinball::keyRelease(unsigned char key)
{
	if (key == _tecla || toupper(key) == _tecla) {
		_activado = false;
	}
}

void FlippersPinball::update(float t)
{
	ObjetoPinball::update(t);

	// Aplicar impulso pendiente de la colisión de forma segura antes de simulate()
	if (_pelotaAImpulsar) {
		_pelotaAImpulsar->wakeUp();
		_pelotaAImpulsar->setLinearVelocity(_velocidadPendiente);
		_pelotaAImpulsar = nullptr;
	}

	PxRigidDynamic* actorPala = _solido->comprobarDinamico();
	if (!actorPala) return;
	actorPala->wakeUp();

	// Velocidad angular del motor: muy rápida al subir (22 rad/s), controlada al bajar (-14 rad/s)
	float signo = _esIzquierdo ? 1.0f : -1.0f;
	float velObjetivo = _activado ? (signo * 22.0f) : (-signo * 14.0f);

	_joint->setDriveVelocity(velObjetivo);
}

void FlippersPinball::onCollision(ObjetoPinball* otro)
{
	// Si la pala está subiendo activa y golpea la pelota, le damos un golpe extra realista
	if (otro && otro->getTipo() == "pelota" && _activado) {
		PxRigidDynamic* actorPala = _solido->comprobarDinamico();
		PxRigidDynamic* actorPelota = otro->getSolido()->comprobarDinamico();

		if (actorPala && actorPelota) {
			// Calculamos la distancia desde el pivote al punto de impacto (más lejos = más velocidad lineal v = w * r)
			PxVec3 r = actorPelota->getGlobalPose().p - _pivote->getGlobalPose().p;
			float distanciaPivote = r.magnitude();
			float velAngular = std::abs(actorPala->getAngularVelocity().z);

			if (velAngular > 2.0f) {
				// Dirección perpendicular al brazo de la pala hacia arriba
				PxVec3 dirGolpe = _esIzquierdo ? PxVec3(-r.y, r.x, 0.0f) : PxVec3(r.y, -r.x, 0.0f);
				dirGolpe.normalize();
				dirGolpe.y = max(dirGolpe.y, 0.6f); // Asegurar componente ascendente
				dirGolpe.normalize();

				float rapidezGolpe = min(velAngular * distanciaPivote * 1.1f, 32.0f);

				_pelotaAImpulsar = actorPelota;
				_velocidadPendiente = dirGolpe * rapidezGolpe;
			}
		}
	}
}
