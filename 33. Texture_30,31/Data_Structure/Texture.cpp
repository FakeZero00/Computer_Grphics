#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_IMPLEMENTATION

#pragma warning(push, 0)
#include "stb_image.h"
#pragma warning(pop)

#include "Texture.h"
#include <iostream>
#include <utility>
#include <vector>
#include <cmath>
#include <algorithm>

Texture::Texture(const std::string& filePath) : target(GL_TEXTURE_2D), path(filePath) {
	stbi_set_flip_vertically_on_load(true);
	unsigned char* data = stbi_load(("Assets/" + filePath).c_str(), &width, &height, &channels, 0);

	if (data) {
		GLenum internalFormat = GL_RGBA8;
		GLenum dataFormat = GL_RGBA;

		if (channels == 4) {
			internalFormat = GL_RGBA8;
			dataFormat = GL_RGBA;
		}
		else if (channels == 3) {
			internalFormat = GL_RGB8;
			dataFormat = GL_RGB;
		}
		else if (channels == 1) {
			internalFormat = GL_R8;
			dataFormat = GL_RED;
		}

		glGenTextures(1, &id);
		glBindTexture(GL_TEXTURE_2D, id);

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, dataFormat, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);

		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glBindTexture(GL_TEXTURE_2D, 0);
		stbi_image_free(data);
	}
	else {
		std::cout << "텍스처 로드 실패: " << filePath << " (" << stbi_failure_reason() << ")" << std::endl;
	}
}

Texture::~Texture() {
	if (id != 0) glDeleteTextures(1, &id);
}

Texture::Texture(Texture&& other) noexcept
	: id(other.id), target(other.target), width(other.width), height(other.height), channels(other.channels), path(std::move(other.path)) {
	other.id = 0;
	other.target = GL_TEXTURE_2D;
}

Texture& Texture::operator=(Texture&& other) noexcept {
	if (this != &other) {
		if (id != 0) glDeleteTextures(1, &id);
		id = other.id;
		target = other.target;
		width = other.width;
		height = other.height;
		channels = other.channels;
		path = std::move(other.path);
		other.id = 0;
		other.target = GL_TEXTURE_2D;
	}
	return *this;
}

void Texture::Bind(GLuint unit) const {
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(target, id);
}

Texture* Texture::CreateCubemapFromEquirectangular(const std::string& filePath, int faceSize) {
	stbi_set_flip_vertically_on_load(false);
	int srcW = 0, srcH = 0, srcChannels = 0;
	unsigned char* data = stbi_load(("Assets/" + filePath).c_str(), &srcW, &srcH, &srcChannels, 3);

	Texture* tex = new Texture();
	tex->target = GL_TEXTURE_CUBE_MAP;
	tex->width = faceSize;
	tex->height = faceSize;
	tex->channels = 3;
	tex->path = filePath;

	if (!data) {
		std::cout << "큐브맵 파노라마 로드 실패: " << filePath << " (" << stbi_failure_reason() << ")" << std::endl;
		return tex;
	}

	glGenTextures(1, &tex->id);
	glBindTexture(GL_TEXTURE_CUBE_MAP, tex->id);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	const float PI = 3.14159265359f;
	std::vector<unsigned char> facePixels(static_cast<size_t>(faceSize) * faceSize * 3);

	for (int face = 0; face < 6; ++face) {
		for (int y = 0; y < faceSize; ++y) {
			float v = 2.0f * (y + 0.5f) / static_cast<float>(faceSize) - 1.0f;
			for (int x = 0; x < faceSize; ++x) {
				float u = 2.0f * (x + 0.5f) / static_cast<float>(faceSize) - 1.0f;

				// OpenGL 큐브맵 면별 3D 방향 벡터
				float dx = 0.0f, dy = 0.0f, dz = 0.0f;
				switch (face) {
				case 0: dx = 1.0f; dy = -v;    dz = -u;    break; // +X
				case 1: dx = -1.0f; dy = -v;    dz = u;    break; // -X
				case 2: dx = u;    dy = 1.0f; dz = v;    break; // +Y
				case 3: dx = u;    dy = -1.0f; dz = -v;    break; // -Y
				case 4: dx = u;    dy = -v;    dz = 1.0f; break; // +Z
				case 5: dx = -u;    dy = -v;    dz = -1.0f; break; // -Z
				}

				float len = std::sqrt(dx * dx + dy * dy + dz * dz);
				dx /= len; dy /= len; dz /= len;

				// 구면 좌표계 -> 파노라마 UV [0, 1]
				float uNorm = std::atan2(dz, dx) / (2.0f * PI) + 0.5f;
				float vNorm = 0.5f - std::asin(std::clamp(dy, -1.0f, 1.0f)) / PI;

				// 이중 선형 보간(Bilinear Sampling)으로 경계 이음새 방지
				float fx = uNorm * srcW - 0.5f;
				fx = std::fmod(fx, static_cast<float>(srcW));
				if (fx < 0.0f) fx += srcW;
				float fy = std::clamp(vNorm * srcH - 0.5f, 0.0f, static_cast<float>(srcH - 1));

				int x0 = static_cast<int>(std::floor(fx)) % srcW;
				int x1 = (x0 + 1) % srcW;
				int y0 = static_cast<int>(std::floor(fy));
				int y1 = std::min(y0 + 1, srcH - 1);

				float tx = fx - std::floor(fx);
				float ty = fy - y0;

				size_t dstIdx = (static_cast<size_t>(y) * faceSize + x) * 3;
				for (int c = 0; c < 3; ++c) {
					float c00 = data[(y0 * srcW + x0) * 3 + c];
					float c10 = data[(y0 * srcW + x1) * 3 + c];
					float c01 = data[(y1 * srcW + x0) * 3 + c];
					float c11 = data[(y1 * srcW + x1) * 3 + c];

					float top = c00 + (c10 - c00) * tx;
					float bot = c01 + (c11 - c01) * tx;
					facePixels[dstIdx + c] = static_cast<unsigned char>(top + (bot - top) * ty);
				}
			}
		}

		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB8,
			faceSize, faceSize, 0, GL_RGB, GL_UNSIGNED_BYTE, facePixels.data());
	}

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	stbi_image_free(data);

	return tex;
}

Texture* Texture::CreateCubemap(const std::array<std::string, 6>& facePaths) {
	stbi_set_flip_vertically_on_load(false);

	Texture* tex = new Texture();
	tex->target = GL_TEXTURE_CUBE_MAP;
	tex->channels = 3;
	tex->path = facePaths[0];

	glGenTextures(1, &tex->id);
	glBindTexture(GL_TEXTURE_CUBE_MAP, tex->id);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	for (int i = 0; i < 6; ++i) {
		int w = 0, h = 0, ch = 0;
		unsigned char* data = stbi_load(("Assets/" + facePaths[i]).c_str(), &w, &h, &ch, 3);
		if (data) {
			tex->width = w;
			tex->height = h;
			glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
			stbi_image_free(data);
		}
		else {
			std::cout << "큐브맵 면 로드 실패: " << facePaths[i] << " (" << stbi_failure_reason() << ")" << std::endl;
		}
	}

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	return tex;
}