#pragma once
#include <GL/glew.h>
#include <string>
#include <array>

class Texture {
public:
	GLuint id = 0;
	GLenum target = GL_TEXTURE_2D;
	int width = 0, height = 0, channels = 0;
	std::string path;

	Texture() = default;
	Texture(const std::string& filePath);
	~Texture();

	Texture(const Texture&) = delete;
	Texture& operator=(const Texture&) = delete;
	Texture(Texture&& other) noexcept;
	Texture& operator=(Texture&& other) noexcept;

	// 2:1 파노라마(Equirectangular) 1장을 6면 큐브맵으로 변환해 생성
	static Texture* CreateCubemapFromEquirectangular(const std::string& filePath, int faceSize = 512);
	// (+X, -X, +Y, -Y, +Z, -Z) 6장 개별 이미지로 큐브맵 생성
	static Texture* CreateCubemap(const std::array<std::string, 6>& facePaths);

	void Bind(GLuint unit = 0) const;
};