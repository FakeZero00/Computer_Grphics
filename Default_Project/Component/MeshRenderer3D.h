#pragma once
#include "Component.h"
#include "Material.h"
#include <vector>

class Mesh;
class Material;

class MeshRenderer3D : public Component {
public:
	bool isValid = true;
	bool isWireframe = false;
	int renderPassFilter = 0; // 0: 전체, 1: 불투명 서브메시만, 2: 반투명 서브메시만

	Mesh* mesh;
	vector<Material*> materials;

	MeshRenderer3D(Mesh* mesh, Material* material);
	MeshRenderer3D(Mesh* mesh, const vector<Material*>& materials);

	bool HasOpaqueMaterial() const;
	bool HasTransparentMaterial() const;

	void Render(Camera* activeCamera) override;

	static Component* CreateFromJson(Object* obj, const json& props, const map<string, Object*>& spawnedObjects);
};