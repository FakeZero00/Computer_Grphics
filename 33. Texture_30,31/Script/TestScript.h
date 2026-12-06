#pragma once
#include "Component.h"
#include "../AllComponent.h"
#include "Object.h"

class TestScript : public Component {
private:
	Transform* tf;

	Object* cube;
	MeshRenderer3D* cubeMr;
	Object* pyramid;
	MeshRenderer3D* pyramidMr;

	InputManager* inputManager;

	bool isTransparent = false;

public:
	void Start() override;
	void Update(float deltaTime) override;

	static Component* CreateFromJson(Object* obj, const json& props, const map<string, Object*>& spawnedObjects);
};