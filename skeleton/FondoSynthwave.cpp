#include "FondoSynthwave.h"

FondoSynthwave::FondoSynthwave(
	int numFranjas,
	float minY,
	float maxY,
	float semiAncho,
	float centroX,
	float posZ,
	const Vector4& color1,
	const Vector4& color2,
	const Vector4& color3
)
	: _tiempo(0.0f),
	_color1(color1),
	_color2(color2),
	_color3(color3)
{
	crearFranjas(numFranjas, minY, maxY, semiAncho, centroX, posZ);
}

FondoSynthwave::~FondoSynthwave()
{
	limpiar();
}

void FondoSynthwave::crearFranjas(int numFranjas, float minY, float maxY, float semiAncho, float centroX, float posZ)
{
	limpiar();

	const float alturaTotal = maxY - minY;
	const float altoFranja = alturaTotal / static_cast<float>(numFranjas);

	for (int i = 0; i < numFranjas; ++i) {
		float y = minY + (i + 0.5f) * altoFranja;
		PxTransform* tr = new PxTransform(PxVec3(centroX, y, posZ));
		// +0.15f extra en Y para evitar rendijas entre franjas
		PxShape* shape = CreateShape(PxBoxGeometry(semiAncho, (altoFranja * 0.5f) + 0.15f, 0.2f));
		RenderItem* item = new RenderItem(shape, tr, _color1);

		_transforms.push_back(tr);
		_franjas.push_back(item);
	}
}

void FondoSynthwave::update(float t)
{
	_tiempo += t;

	const int n = static_cast<int>(_franjas.size());
	if (n <= 1) return;

	auto lerpColor = [](const Vector4& a, const Vector4& b, float k) {
		return Vector4(
			a.x + (b.x - a.x) * k,
			a.y + (b.y - a.y) * k,
			a.z + (b.z - a.z) * k,
			1.0f
		);
		};

	for (int i = 0; i < n; ++i) {
		if (!_franjas[i]) continue;

		float v = static_cast<float>(i) / static_cast<float>(n - 1);

		// Onda de calor suave
		float ondaCalor = 0.06f * std::sin(v * 10.0f - _tiempo * 2.5f)
			+ 0.03f * std::sin(v * 18.0f + _tiempo * 1.7f);

		float vAnim = (std::max)(0.0f, (std::min)(1.0f, v + ondaCalor));

		// Ahora usa los 3 colores configurables (_color1 abajo, _color2 centro, _color3 arriba)
		Vector4 colorFinal = (vAnim < 0.5f)
			? lerpColor(_color1, _color2, vAnim * 2.0f)
			: lerpColor(_color2, _color3, (vAnim - 0.5f) * 2.0f);

		float pulso = 0.90f + 0.10f * std::sin(_tiempo * 2.0f + v * 6.0f);
		_franjas[i]->color = Vector4(
			colorFinal.x * pulso,
			colorFinal.y * pulso,
			colorFinal.z * pulso,
			1.0f
		);
	}
}

void FondoSynthwave::limpiar()
{
	for (RenderItem* item : _franjas) {
		if (item) item->release();
	}
	_franjas.clear();

	for (PxTransform* tr : _transforms) {
		delete tr;
	}
	_transforms.clear();
}

void FondoSynthwave::setColores(const Vector4& c1, const Vector4& c2, const Vector4& c3)
{
	_color1 = c1;
	_color2 = c2;
	_color3 = c3;
}