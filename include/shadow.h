#pragma once

#include "bitmap.h"

#include <string>


struct ShadowStruct
{
	unsigned int FBO;
	unsigned int Texture;
};

ShadowStruct setup_shadowmap(int w, int h)
{
	ShadowStruct shadow;

	glGenFramebuffers(1, &shadow.FBO);
	glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
	glGenTextures(1, &shadow.Texture);
	glBindTexture(GL_TEXTURE_2D, shadow.Texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, w, h, 0, 
		GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
		shadow.Texture, 0);

	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);


	return shadow;

}

ShadowStruct setup_cubeMap(int w, int h)
{
	ShadowStruct shadow;

	glGenTextures(1, &shadow.Texture);
	glBindTexture(GL_TEXTURE_CUBE_MAP, shadow.Texture);

	for (unsigned int i = 0; i < 6; ++i)
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT32F,
			w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BORDER_COLOR, borderColor);

	glGenFramebuffers(1, &shadow.FBO);
	glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
	glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, shadow.Texture, 0);

	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	return shadow;

}

ShadowStruct setup_cascade_shadowmap(int w, int h, int shadowCascadeLevel)
{
	ShadowStruct shadow;
	glGenTextures(1, &shadow.Texture);
	glBindTexture(GL_TEXTURE_2D_ARRAY, shadow.Texture);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, w, h, int(shadowCascadeLevel) + 1,
		0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	constexpr float bordercolor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, bordercolor);
	glCreateFramebuffers(1, &shadow.FBO);
	glBindFramebuffer(GL_FRAMEBUFFER, shadow.FBO);
	glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, shadow.Texture, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	int status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!";
		throw 0;
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	return shadow;
}


void saveShadowMapToBitmap(unsigned int Texture, int w, int h)
{
	float* pixelBuffer = (float*)malloc(sizeof(float) * w * h);// [] ;
	glBindTexture(GL_TEXTURE_2D, Texture);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, GL_FLOAT, pixelBuffer);

	char* charBuffer = (char*)malloc(sizeof(unsigned char) * w * h * 3);

	for (int y = 0; y < h; y++)
	{
		for (int x = 0; x < w; x++)
		{
			charBuffer[(y * w * 3) + (x * 3) + 0] = pixelBuffer[(y * w) + x] * 255;
			charBuffer[(y * w * 3) + (x * 3) + 1] = pixelBuffer[(y * w) + x] * 255;
			charBuffer[(y * w * 3) + (x * 3) + 2] = pixelBuffer[(y * w) + x] * 255;
		}

	}

	BITMAPINFOHEADER infoHdr;
	infoHdr.biSize = 40;
	infoHdr.biWidth = w;
	infoHdr.biHeight = h;
	infoHdr.biPlanes = 1;
	infoHdr.biBitCount = 24;
	infoHdr.biCompression = 0;
	infoHdr.biSizeImage = sizeof(unsigned char) * w * h * 3;
	infoHdr.biXPelsPerMeter = 0;
	infoHdr.biYPelsPerMeter = 0;
	infoHdr.biClrUsed = 0;
	infoHdr.biClrImportant = 0;

	BITMAPFILEHEADER fileHdr;
	fileHdr.bfType = 19778;
	fileHdr.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + (sizeof(unsigned char) * w * h * 3);
	fileHdr.bfReserved1 = 0;
	fileHdr.bfReserved2 = 0;
	fileHdr.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
	savebitmap("shadowMap.bmp", (unsigned char*)charBuffer, &infoHdr, &fileHdr);

	free(charBuffer);
	free(pixelBuffer);
}

void saveShadowMapToBitmap(unsigned int Texture, int w, int h, int num)
{
	float* pixelBuffer = (float*)malloc(sizeof(float) * w * h);// [] ;
	glBindTexture(GL_TEXTURE_2D, Texture);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, GL_FLOAT, pixelBuffer);

	char* charBuffer = (char*)malloc(sizeof(unsigned char) * w * h * 3);

	for (int y = 0; y < h; y++)
	{
		for (int x = 0; x < w; x++)
		{
			charBuffer[(y * w * 3) + (x * 3) + 0] = pixelBuffer[(y * w) + x] * 255;
			charBuffer[(y * w * 3) + (x * 3) + 1] = pixelBuffer[(y * w) + x] * 255;
			charBuffer[(y * w * 3) + (x * 3) + 2] = pixelBuffer[(y * w) + x] * 255;
		}

	}

	BITMAPINFOHEADER infoHdr;
	infoHdr.biSize = 40;
	infoHdr.biWidth = w;
	infoHdr.biHeight = h;
	infoHdr.biPlanes = 1;
	infoHdr.biBitCount = 24;
	infoHdr.biCompression = 0;
	infoHdr.biSizeImage = sizeof(unsigned char) * w * h * 3;
	infoHdr.biXPelsPerMeter = 0;
	infoHdr.biYPelsPerMeter = 0;
	infoHdr.biClrUsed = 0;
	infoHdr.biClrImportant = 0;

	BITMAPFILEHEADER fileHdr;
	fileHdr.bfType = 19778;
	fileHdr.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + (sizeof(unsigned char) * w * h * 3);
	fileHdr.bfReserved1 = 0;
	fileHdr.bfReserved2 = 0;
	fileHdr.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

	std::string name = "Shadows/shadowMap" + std::to_string(num) + ".bmp";
	savebitmap(name.c_str(), (unsigned char*)charBuffer, &infoHdr, &fileHdr);

	free(charBuffer);
	free(pixelBuffer);
}




void saveShadowCubeMapToBitmaps(unsigned int cubeMapTex, int w, int h)
{
	float* pixelBuffer = (float*)malloc(sizeof(float) * w * h);
	char* charBuffer = (char*)malloc(sizeof(unsigned char) * w * h * 3);

	GLenum faceTargets[6] = {
		GL_TEXTURE_CUBE_MAP_POSITIVE_X,
		GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
		GL_TEXTURE_CUBE_MAP_POSITIVE_Y,
		GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
		GL_TEXTURE_CUBE_MAP_POSITIVE_Z,
		GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
	};

	for (int face = 0; face < 6; ++face)
	{
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapTex);
		glGetTexImage(faceTargets[face], 0, GL_DEPTH_COMPONENT, GL_FLOAT, pixelBuffer);

		// Convert depth float (0.0 to 1.0) to RGB grayscale
		for (int y = 0; y < h; ++y)
		{
			for (int x = 0; x < w; ++x)
			{
				int idx = (y * w + x);
				unsigned char value = (unsigned char)(glm::clamp(pixelBuffer[idx], 0.0f, 1.0f) * 255.0f);
				charBuffer[(y * w * 3) + (x * 3) + 0] = value;
				charBuffer[(y * w * 3) + (x * 3) + 1] = value;
				charBuffer[(y * w * 3) + (x * 3) + 2] = value;
			}
		}

		// Setup bitmap headers
		BITMAPINFOHEADER infoHdr = {};
		infoHdr.biSize = 40;
		infoHdr.biWidth = w;
		infoHdr.biHeight = -h; // negative = top-down
		infoHdr.biPlanes = 1;
		infoHdr.biBitCount = 24;
		infoHdr.biCompression = 0;
		infoHdr.biSizeImage = w * h * 3;

		BITMAPFILEHEADER fileHdr = {};
		fileHdr.bfType = 0x4D42;
		fileHdr.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + infoHdr.biSizeImage;
		fileHdr.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

		// Output filename per face
		char filename[64];
		std::snprintf(filename, sizeof(filename), "shadowMap_face_%d.bmp", face);
		savebitmap(filename, (unsigned char*)charBuffer, &infoHdr, &fileHdr);
	}

	free(charBuffer);
	free(pixelBuffer);
}


void saveCascadeShadowMapToBitmaps(
	GLuint textureArray, // your GL_TEXTURE_2D_ARRAY
	int width,
	int height,
	int numLevels,       // number of layers in the array
	const std::string& outDir = "./"  // where to write the .bmp files
) {
	// Create & bind an FBO for reading each layer
	GLuint fbo;
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);

	// We'll read back depth into this float buffer
	std::vector<float> depthBuffer(width * height);

	// Single RGB buffer for writing out the bitmap
	std::vector<unsigned char> rgbBuffer(width * height * 3);

	// No color draw/read needed
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	for (int layer = 0; layer < numLevels; ++layer) {
		// Attach only this layer of the 2D array as the depth attachment
		glFramebufferTextureLayer(
			GL_FRAMEBUFFER,
			GL_DEPTH_ATTACHMENT,
			textureArray,
			0,      // mipmap level
			layer   // array layer
		);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			std::cerr << "ERROR: Framebuffer incomplete for layer " << layer << "\n";
			continue;
		}

		// Read the depth from the FBO
		glReadPixels(
			0, 0, width, height,
			GL_DEPTH_COMPONENT,
			GL_FLOAT,
			depthBuffer.data()
		);

		// Convert depth [0..1] floats to 0..255 grayscale
		for (int i = 0; i < width * height; ++i) {
			unsigned char v = static_cast<unsigned char>(
				std::clamp(depthBuffer[i], 0.0f, 1.0f) * 255.0f
				);
			rgbBuffer[3 * i + 0] = v;
			rgbBuffer[3 * i + 1] = v;
			rgbBuffer[3 * i + 2] = v;
		}

		// Prepare BMP headers
		BITMAPINFOHEADER infoHdr = {};
		infoHdr.biSize = 40;
		infoHdr.biWidth = width;
		infoHdr.biHeight = height;
		infoHdr.biPlanes = 1;
		infoHdr.biBitCount = 24;
		infoHdr.biCompression = 0;
		infoHdr.biSizeImage = width * height * 3;
		infoHdr.biXPelsPerMeter = 0;
		infoHdr.biYPelsPerMeter = 0;
		infoHdr.biClrUsed = 0;
		infoHdr.biClrImportant = 0;

		BITMAPFILEHEADER fileHdr = {};
		fileHdr.bfType = 0x4D42; // 'BM'
		fileHdr.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + infoHdr.biSizeImage;
		fileHdr.bfReserved1 = 0;
		fileHdr.bfReserved2 = 0;
		fileHdr.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

		// Construct output filename
		std::string filename = outDir + "/cascade_shadow_" + std::to_string(layer) + ".bmp";

		// Write the BMP file
		savebitmap(
			filename.c_str(),
			rgbBuffer.data(),
			&infoHdr,
			&fileHdr
		);
	}

	// Cleanup
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDeleteFramebuffers(1, &fbo);
}
