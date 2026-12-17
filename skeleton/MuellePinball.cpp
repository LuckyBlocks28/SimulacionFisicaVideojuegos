#include "MuellePinball.h"

MuellePinball::MuellePinball(PxPhysics* physics, PxScene* scene, const PxTransform& poseInicial, float recorridoMax,	float kMuelle, float amortiguacion,	int numEsferas)
	: ObjetoPinball("muelle"),
	_scene(scene),	_posReposo(poseInicial.p),	_recorridoMax(recorridoMax), _kMuelle(kMuelle),	_amortiguacion(amortiguacion), _cargando(false), _numEsferas(numEsferas)
{
	// Dirección de disparo vertical hacia arriba (+Y)
	_dirDisparo = PxVec3(0.0f, 1.0f, 0.0f);

	// Anclaje fijo en la posición de reposo
	_anclaje = physics->createRigidStatic(poseInicial);
	scene->addActor(*_anclaje);

	// Cabezal del muelle (caja horizontal que empuja la bola hacia arriba)
	_solido = SistemaSolidoRigido::crearCajaDinamica(
		physics, scene, poseInicial,
		Vector3(1.0f, 0.6f, 0.8f), // Semiancho 1.0, semialto 0.6
		1.0f,
		Vector4(0.95f, 0.6f, 0.1f, 1.0f)
	);
	_solido->getActor()->userData = this;

	PxRigidDynamic* embolo = _solido->comprobarDinamico();
	embolo->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, true); // El muelle sostiene su propio peso en reposo
	embolo->setWakeCounter(10000.0f);
	embolo->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);

	// 3. Rotamos el frame local del joint +90 grados en Z para alinear su eje X local con el eje Y mundial
	PxTransform frameVertical(PxVec3(0.0f), PxQuat(PxHalfPi, PxVec3(0.0f, 0.0f, 1.0f)));

	_joint = PxPrismaticJointCreate(*physics, _anclaje, frameVertical, embolo, frameVertical);
	// Permite bajar hasta -recorridoMax y sobrepasar ligeramente (+1.2f) el reposo al disparar
	_joint->setLimit(PxJointLinearLimitPair(physics->getTolerancesScale(), -_recorridoMax, 1.2f));
	_joint->setPrismaticJointFlag(PxPrismaticJointFlag::eLIMIT_ENABLED, true);

	_posBaseVisual = _posReposo - _dirDisparo * (_recorridoMax + 0.8f);

	PxShape* esferaShape = CreateShape(PxSphereGeometry(0.28f));
	for (int i = 0; i < _numEsferas; ++i) {
		PxTransform* tf = new PxTransform(_posBaseVisual);
		RenderItem* ri = new RenderItem(esferaShape, tf, Vector4(0.85f, 0.85f, 0.85f, 1.0f));
		_transformsEsferas.push_back(tf);
		_itemsEsferas.push_back(ri);
	}
}

MuellePinball::~MuellePinball()
{
	for (RenderItem* ri : _itemsEsferas) {
		if (ri) ri->release();
	}
	_itemsEsferas.clear();

	for (PxTransform* tf : _transformsEsferas) {
		delete tf;
	}
	_transformsEsferas.clear();

	if (_joint) { _joint->release(); _joint = nullptr; }
	if (_anclaje) { _anclaje->release(); _anclaje = nullptr; }
}

void MuellePinball::keyPress(unsigned char key)
{
	if (key == ' ') {
		_cargando = true;
	}
}

void MuellePinball::keyRelease(unsigned char key)
{
	if (key == ' ') {
		_cargando = false;
	}
}

void MuellePinball::update(float t)
{
	ObjetoPinball::update(t);

	// Aplicar impulso pendiente de la colisión de forma segura antes de simulate()
	if (_pelotaAImpulsar) {
		_pelotaAImpulsar->wakeUp();
		_pelotaAImpulsar->setLinearVelocity(_velocidadPendiente);
		_pelotaAImpulsar = nullptr;
	}

	PxRigidDynamic* d = _solido->comprobarDinamico();
	if (!d) return;

	d->wakeUp();
	PxVec3 posActual = d->getGlobalPose().p;
	PxVec3 velActual = d->getLinearVelocity();

	// Desplazamiento escalar respecto al reposo (negativo = comprimido hacia abajo)
	float desplazamientoY = (posActual - _posReposo).dot(_dirDisparo);
	float velocidadY = velActual.dot(_dirDisparo);

	if (_cargando) {
		// Comprime el muelle suavemente hacia abajo (-Y) hasta el límite
		if (desplazamientoY > -_recorridoMax) {
			d->setLinearVelocity(-_dirDisparo * 5.0f);
		}
		else {
			d->setLinearVelocity(PxVec3(0.0f));
		}
	}
	else {
		// Comportamiento físico real de muelle amortiguado: a = -k * y - c * v
		// Cuanto más abajo lo llevaste (mayor |desplazamientoY|), mayor fuerza genera hacia +Y
		float aceleracionY = (-_kMuelle * desplazamientoY) - (_amortiguacion * velocidadY);
		d->addForce(_dirDisparo * aceleracionY, PxForceMode::eACCELERATION);
	}

	PxVec3 inicio = _posBaseVisual;
	PxVec3 fin = posActual - _dirDisparo * 0.6f; // 0.6f = semialto de la caja del cabezal

	for (int i = 0; i < _numEsferas; ++i) {
		float alpha = static_cast<float>(i + 1) / static_cast<float>(_numEsferas + 1);
		PxVec3 p = inicio + (fin - inicio) * alpha;
		// p.x += (i % 2 == 0 ? 0.25f : -0.25f); // Descomenta si quieres efecto zigzag
		_transformsEsferas[i]->p = p;
	}
}

void MuellePinball::onCollision(ObjetoPinball* otro)
{
	if (otro && otro->getTipo() == "pelota" && !_cargando) {
		PxRigidDynamic* actorMuelle = _solido->comprobarDinamico();
		PxRigidDynamic* actorPelota = otro->getSolido()->comprobarDinamico();

		if (actorMuelle && actorPelota) {
			float velMuelleY = actorMuelle->getLinearVelocity().dot(_dirDisparo);

			// Solo impulsa si el muelle está subiendo (+Y)
			if (velMuelleY > 0.2f) {
				_pelotaAImpulsar = actorPelota;
				// Conserva la velocidad horizontal previa de la pelota (si la hubiera) y le aplica el impulso vertical
				PxVec3 velActualPelota = actorPelota->getLinearVelocity();
				_velocidadPendiente = PxVec3(velActualPelota.x, velMuelleY * 1.35f, velActualPelota.z);
			}
		}
	}
}