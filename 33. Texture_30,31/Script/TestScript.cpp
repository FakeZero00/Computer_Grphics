#include "TestScript.h"
#include "Material.h"

void TestScript::Start() {
	tf = gameObject->GetComponent<Transform>();

	cubeMr = cube->GetComponent<MeshRenderer3D>();
	pyramidMr = pyramid->GetComponent<MeshRenderer3D>();

	inputManager = &gameObject->ctx.inputManager;
}

void TestScript::Update(float deltaTime) {
	if(inputManager->GetKeyDown(GLFW_KEY_C)) {
		cube->SetisValid(true);
		pyramid->SetisValid(false);
	}
	if (inputManager->GetKeyDown(GLFW_KEY_P)) {
		cube->SetisValid(false);
		pyramid->SetisValid(true);
	}

	if (inputManager->GetKeyPressed(GLFW_KEY_LEFT_SHIFT) &&
		inputManager->GetKeyPressed(GLFW_KEY_X)) {
		tf->Rotate(90.0f * deltaTime, 0.0f, 0.0f);
	}
	else if (inputManager->GetKeyPressed(GLFW_KEY_X)) {
		tf->Rotate(-90.0f * deltaTime, 0.0f, 0.0f);
	}

	if (inputManager->GetKeyPressed(GLFW_KEY_LEFT_SHIFT) &&
		inputManager->GetKeyPressed(GLFW_KEY_Y)) {
		tf->Rotate( 0.0f, 90.0f * deltaTime, 0.0f);
	}
	else if (inputManager->GetKeyPressed(GLFW_KEY_Y)) {
		tf->Rotate( 0.0f, -90.0f * deltaTime, 0.0f);
	}

	if (inputManager->GetKeyDown(GLFW_KEY_B)) {
		isTransparent = !isTransparent;
		if (isTransparent) {
			cubeMr->materials[0]->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 0.3f));
			pyramidMr->materials[0]->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 0.3f));
		}
		else {
			cubeMr->materials[0]->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 1.0f));
			pyramidMr->materials[0]->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 1.0f));
		}
	}

	if (inputManager->GetKeyDown(GLFW_KEY_S)) {
		tf->SetLocalRotation(vec3(0.0f, 0.0f, 0.0f));

		cubeMr->materials[0]->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 1.0f));
		pyramidMr->materials[0]->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 1.0f));

		cube->SetisValid(true);
		pyramid->SetisValid(false);
	}
}

Component* TestScript::CreateFromJson(Object* obj, const json& props, const map<string, Object*>& spawnedObjects) {
	TestScript* testScript = obj->AddComponent<TestScript>();
	
	if (props.contains("cube")) testScript->cube = spawnedObjects.at(props["cube"]);
	if (props.contains("pyramid")) testScript->pyramid = spawnedObjects.at(props["pyramid"]);

	return testScript;
}

REGISTER_COMPONENT(TestScript);