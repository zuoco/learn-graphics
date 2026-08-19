# 20-高级纹理：软件渲染器纹理映射

本课程在自研软件光栅化管线中实现完整的纹理映射流程：从图片加载、UV 坐标插值，到纹理采样、滤波与环绕，并模拟 OpenGL 风格的纹理 API。渲染结果通过 Slint UI 实时显示。

## 核心问题

1. **如何把图片变成纹理对象**：用 stb_image 加载图片并转换为 RGBA 缓冲，封装 `genTexture / bindTexture / texImage2D / texParameter` 等 OpenGL 风格接口。
2. **如何给三角形贴图**：UV 坐标作为顶点属性传入着色器，光栅化阶段逐片元插值，片元着色器按 UV 采样纹理颜色。
3. **如何保证透视正确**：屏幕空间线性插值 UV 会产生透视失真，需要先对 `UV / w` 插值，再做 `1/w` 透视恢复。
4. **如何控制采样质量与边缘**：实现最近邻（NEAREST）与双线性（LINEAR）滤波，以及 REPEAT / MIRROR 两种环绕模式。
5. **如何实时显示**：帧缓冲颜色按行翻转 Y 轴后拷贝到 Slint 的 `SharedPixelBuffer`，由 `Image` 组件展示。

核心代码：  
```bash
gpu/texture.h
gpu/shader/textureShader.h
```

使用纹理着色器： 
------
```C++
sgl->useProgram(shader); // 纹理着色器 
```
------
```C++
	// 纹理着色器
	shader = new TextureShader();

	// load texture
	const std::string texturePath = getExecutableDir() + "/assets/textures/goku.jpg";
	image = Image::createImage(texturePath);
	if (!image) {
		delete shader;
		shader = nullptr;
		return false;
	}

	texture = sgl->genTexture();       // 纹理对象
	sgl->bindTexture(texture);  // 绑定纹理对象
	sgl->texImage2D(image->mWidth, image->mHeight, image->mData);  // 给纹理对象添加纹理数据
	sgl->texParameter(TEXTURE_FILTER, TEXTURE_FILTER_LINEAR);   // 设置当前纹理对象的采样方法
	sgl->texParameter(TEXTURE_WRAP_U, TEXTURE_WRAP_REPEAT);     // 设置当前纹理对象的采样方法
	sgl->texParameter(TEXTURE_WRAP_V, TEXTURE_WRAP_REPEAT);     // 设置当前纹理对象的采样方法
	sgl->bindTexture(0);        // 解除绑定
```
------
```C++
		// 调用纹理着色器进行像素着色
		mShader->fragmentShader(rasterOutputs[i], fsOutput, mTextureMap);
```

## 构建与运行

```bash
cmake -S . -B build
cmake --build build -j
./build/softRenderer
```

配置时要求 Slint 位于 `./slint`（通过 `CMAKE_PREFIX_PATH` 指定）。纹理资源位于 `assets/textures/`，构建时会自动拷贝到可执行文件目录。
