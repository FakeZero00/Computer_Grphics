#include "Common.h"
using namespace std;

/////////////씬 임포트/////////////
#include "Default_Scene.h"
///////////////////////////////////

void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
void InputProcess(GLFWwindow* window);
void DrawScene(GLFWwindow* window);
Object* Instantiate(AppContext& ctx, string name);
Object* FindObject(AppContext& ctx, string name);

map<string, GLuint> vertexShaders;
map<string, GLuint> fragmentShaders;
map<string, GLuint> shaders;

//스크린 사이즈 설정
ScreenSize screenSize{ 1920, 1080 };

//Mesh, Material, Texture, Font 객체 캐시
map<string, Mesh*> meshChache;
map<string, Material*> materialChache;
map<string, Texture*> textureChache;
map<string, Font*> fontChache;

int main(int argc, char** argv) {
	//GLFW 초기화
	if (!glfwInit()) {
		cerr << "GLFW 초기화 실패" << endl;
		return -1;
	}

	//OpenGL 버전 설정
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	//윈도우 생성
	GLFWwindow* window = glfwCreateWindow(screenSize.width, screenSize.height, "OpenGL Window", nullptr, nullptr);
	if (!window) {
		cerr << "윈도우 생성 실패" << endl;
		glfwTerminate();
		return -1;
	}

	//컨텍스트 설정
	glfwMakeContextCurrent(window);

	//GLEW 초기화
	glewExperimental = GL_TRUE;	//최신 기능 사용
	if (glewInit() != GLEW_OK) {
		cerr << "GLEW 초기화 실패" << endl;
		glfwTerminate();
		return -1;
	}

	//은면 제거 활성화(Z-Buffer)
	glEnable(GL_DEPTH_TEST);

	//Back Face Culling 활성화
	glEnable(GL_CULL_FACE);
	//glCullFace(GL_BACK);
	//glFrontFace(GL_CW);

	// 큐브맵 모서리 이음새 보간 활성화
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

	//////////////////////셰이더 초기화/////////////////////

	make_vertexShaders(vertexShaders, "Debug_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "Debug_fragment.glsl");
	make_shaderProgram("Debug", shaders, vertexShaders["Debug_vertex.glsl"], fragmentShaders["Debug_fragment.glsl"]);

	make_vertexShaders(vertexShaders, "Spline_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "Spline_fragment.glsl");
	make_shaderProgram("Spline", shaders, vertexShaders["Spline_vertex.glsl"], fragmentShaders["Spline_fragment.glsl"]);

	make_vertexShaders(vertexShaders, "Standard_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "Standard_fragment.glsl");
	make_shaderProgram("Standard", shaders, vertexShaders["Standard_vertex.glsl"], fragmentShaders["Standard_fragment.glsl"]);

	make_vertexShaders(vertexShaders, "LocalPosColor_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "LocalPosColor_fragment.glsl");
	make_shaderProgram("LocalPosColor", shaders, vertexShaders["LocalPosColor_vertex.glsl"], fragmentShaders["LocalPosColor_fragment.glsl"]);

	make_vertexShaders(vertexShaders, "ProceduralSkybox_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "ProceduralSkybox_fragment.glsl");
	make_shaderProgram("ProceduralSkybox", shaders, vertexShaders["ProceduralSkybox_vertex.glsl"], fragmentShaders["ProceduralSkybox_fragment.glsl"]);

	make_vertexShaders(vertexShaders, "CubemapSkybox_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "CubemapSkybox_fragment.glsl");
	make_shaderProgram("CubemapSkybox", shaders, vertexShaders["CubemapSkybox_vertex.glsl"], fragmentShaders["CubemapSkybox_fragment.glsl"]);

	make_vertexShaders(vertexShaders, "UI_vertex.glsl");
	make_fragmentShaders(fragmentShaders, "UI_fragment.glsl");
	make_shaderProgram("UI", shaders, vertexShaders["UI_vertex.glsl"], fragmentShaders["UI_fragment.glsl"]);

	//////////////////Mesh, Texture, Material, Font 캐시 초기화//////////////////

	//Mesh 데이터
	meshChache["Cube"] = new Mesh("Default_Cube.obj");
	meshChache["Pyramid"] = new Mesh("Default_Pyramid.obj");
	meshChache["Sphere"] = new Mesh("Default_Sphere.obj");
	meshChache["Torus"] = new Mesh("Default_Torus.obj");
	meshChache["SpotLight"] = new Mesh("Default_SpotLight.obj");
	meshChache["MeetMat"] = new Mesh("MeetMat.obj");

	//Texture 데이터
	textureChache["Color_Grid"] = new Texture("Color_Grid.png");
	textureChache["MeetMat_Head"] = new Texture("MeetMat_Head_BaseColor.png");
	textureChache["MeetMat_Head_Opacity"] = new Texture("MeetMat_Head_Opacity.png");
	textureChache["MeetMat_Body"] = new Texture("MeetMat_Body_BaseColor.png");
	textureChache["MeetMat_Base"] = new Texture("MeetMat_Base_BaseColor.png");
	textureChache["Sky_HDRI_Image"] = Texture::CreateCubemapFromEquirectangular("DaySkyHDRI069B_2K_TONEMAPPED.jpg", 512);

	//Material 데이터
	Material* defaultSkybox = new Material(shaders["ProceduralSkybox"]);
	defaultSkybox->SetVec3("sunDir", vec3(-0.4f, -0.6f, -0.5f));
	defaultSkybox->SetVec3("sunColor", vec3(1.0f, 0.95f, 0.85f));
	defaultSkybox->SetVec3("skyTint", vec3(0.5f, 0.5f, 0.5f));
	defaultSkybox->SetVec3("groundColor", vec3(0.37f, 0.35f, 0.34f));
	defaultSkybox->SetFloat("atmosphereThickness", 1.0f);
	defaultSkybox->SetFloat("exposure", 1.3f);
	defaultSkybox->SetFloat("sunSize", 0.04f);
	defaultSkybox->SetFloat("sunConvergence", 5.0f);

	Material* skyboxMat = new Material(shaders["CubemapSkybox"]);
	skyboxMat->SetTexture("skybox", textureChache["Sky_HDRI_Image"]);
	skyboxMat->SetFloat("exposure", 1.0f);

	Material* darkGreen = new Material(shaders["Standard"]);
	darkGreen->SetVec4("tColor", vec4(0.29f, 0.31f, 0.29f, 1.0f));
	Material* darkGray = new Material(shaders["Standard"]);
	darkGray->SetVec4("tColor", vec4(0.1f, 0.1f, 0.1f, 1.0f));
	Material* lightGray = new Material(shaders["Standard"]);
	lightGray->SetVec4("tColor", vec4(0.34f, 0.34f, 0.39f, 1.0f));
	Material* darkYellow = new Material(shaders["Standard"]);
	darkYellow->SetVec4("tColor", vec4(0.72f, 0.66f, 0.24f, 1.0f));
	Material* black = new Material(shaders["Standard"]);
	black->SetVec4("tColor", vec4(0.0f, 0.0f, 0.0f, 1.0f));
	Material* red = new Material(shaders["Standard"]);
	red->SetVec4("tColor", vec4(1.0f, 0.0f, 0.0f, 1.0f));
	Material* green = new Material(shaders["Standard"]);
	green->SetVec4("tColor", vec4(0.0f, 1.0f, 0.0f, 1.0f));
	Material* blue = new Material(shaders["Standard"]);
	blue->SetVec4("tColor", vec4(0.0f, 0.0f, 1.0f, 1.0f));
	Material* orange = new Material(shaders["Standard"]);
	orange->SetVec4("tColor", vec4(1.0f, 0.5f, 0.0f, 1.0f));
	Material* purple = new Material(shaders["Standard"]);
	purple->SetVec4("tColor", vec4(0.5f, 0.0f, 1.0f, 1.0f));
	Material* colorGrid = new Material(shaders["Standard"]);
	colorGrid->SetTexture("mainTex", textureChache["Color_Grid"]);
	Material* meetMat_Head = new Material(shaders["Standard"]);
	meetMat_Head->SetTexture("mainTex", textureChache["MeetMat_Head"]);
	meetMat_Head->SetTexture("alphaMask", textureChache["MeetMat_Head_Opacity"]);
	Material* meetMat_Body = new Material(shaders["Standard"]);
	meetMat_Body->SetTexture("mainTex", textureChache["MeetMat_Body"]);
	Material* meetMat_Base = new Material(shaders["Standard"]);
	meetMat_Base->SetTexture("mainTex", textureChache["MeetMat_Base"]);
	meetMat_Base->SetVec4("tColor", vec4(1.0f, 1.0f, 1.0f, 0.5f));

	materialChache["DefaultSkybox"] = defaultSkybox;
	materialChache["CubemapSkybox"] = skyboxMat;
	materialChache["LocalPosColor"] = new Material(shaders["LocalPosColor"]);
	materialChache["DarkGreen"] = darkGreen;
	materialChache["DarkGray"] = darkGray;
	materialChache["LightGray"] = lightGray;
	materialChache["DarkYellow"] = darkYellow;
	materialChache["Black"] = black;
	materialChache["Red"] = red;
	materialChache["Green"] = green;
	materialChache["Blue"] = blue;
	materialChache["Orange"] = orange;
	materialChache["Purple"] = purple;
	materialChache["ColorGrid"] = colorGrid;
	materialChache["MeetMat_Head"] = meetMat_Head; 
	materialChache["MeetMat_Body"] = meetMat_Body;
	materialChache["MeetMat_Base"] = meetMat_Base;

	//Font 데이터(폰트 기본 크기는 48.0f로 설정)
	fontChache["arial"] = new Font("arial.ttf", 48.0f);

	//////////////////사용자 정의 초기화////////////////////

	//외부 입력 콜백 함수 설정
	glfwSetKeyCallback(window, KeyCallback);
	glfwSetMouseButtonCallback(window, MouseButtonCallback);
	glfwSetCursorPosCallback(window, CursorPosCallback);

	//윈도우 크기 변경 시 screenSize를 동기화해 주는 콜백
	glfwSetFramebufferSizeCallback(window, [](GLFWwindow* window, int width, int height) {
		screenSize.width = width;
		screenSize.height = height;
		});

	//컨텍스트 변수 생성, 윈도우 객체에 연결
	AppContext ctx;
	glfwSetWindowUserPointer(window, &ctx);
	ctx.bgColor = vec4(0.2f, 0.2f, 0.2f, 1.0f);	//배경색 초기화
	//ctx.skybox = materialChache["DefaultSkybox"];	//스카이박스 초기화
	ctx.skybox = materialChache["CubemapSkybox"];	//스카이박스 초기화

	ColliderManager colliderManager(ctx);

	//시간 초기화
	ctx.time = glfwGetTime();

	/////////////////////////씬 로드/////////////////////////

	Default_Scene defaultScene{screenSize};
	defaultScene.LoadScene(ctx);

	////////////////////////메인 루프////////////////////////

	while (!glfwWindowShouldClose(window)) {
		//시간 계산
		double currentTime = glfwGetTime();
		ctx.deltaTime = currentTime - ctx.time;
		ctx.deltaTime = std::min(ctx.deltaTime, 0.05); //델타타임 제한(너무 큰 값 방지)
		ctx.time = currentTime;

		//입력 처리
		ctx.inputManager.Update();
		InputProcess(window);

		//이벤트 처리
		glfwPollEvents();

		//Start 처리
		for (auto& obj : ctx.Hierarchy) {
			if (obj->isValid && !obj->isStarted) {
				obj->isStarted = true;
				obj->Start();
			}
		}

		//Update 처리
		for (auto& obj : ctx.Hierarchy) {
			if (obj->isValid) obj->Update(ctx.deltaTime);
		}

		//충돌 감지
		colliderManager.Update();

		//추가할 오브젝트가 있다면 Hierarchy에 추가
		if (!ctx.pendingHierarchy.empty()) {
			for (auto& newObj : ctx.pendingHierarchy) {
				ctx.Hierarchy.push_back(move(newObj));
			}
			ctx.pendingHierarchy.clear();
		}

		//추가할 충돌 감지 콜리전이 있다면 CollisionObjects에 추가
		if (!ctx.pendingCollisionObjects.empty()) {
			for (auto& newCol : ctx.pendingCollisionObjects) {
				ctx.CollisionObjects.push_back(newCol);
			}
			ctx.pendingCollisionObjects.clear();
		}

		//추가할 카메라가 있다면 cameras에 추가
		if (!ctx.pendingCameras.empty()) {
			for (auto& newCam : ctx.pendingCameras) {
				ctx.cameras.push_back(newCam);
			}
			ctx.pendingCameras.clear();
		}

		//추가할 UI 컴포넌트가 있다면 uiComponents에 추가
		if (!ctx.pendingUIComponents.empty()) {
			for (auto& newUI : ctx.pendingUIComponents) {
				ctx.uiComponents.push_back(newUI);
			}
			ctx.pendingUIComponents.clear();
		}

		//제거할 오브젝트가 있다면 Hierarchy에서 제거
		if (!ctx.pendingDestroyObjects.empty()) {
			for (auto& targetObj : ctx.pendingDestroyObjects) {
				//CollisionObjects에서도 제거
				auto& collist = ctx.CollisionObjects;
				collist.erase(remove_if(collist.begin(), collist.end(),
					[targetObj](Collider* col) {
						return col->gameObject == targetObj;
					}),
					collist.end());

				//cameras에서도 제거
				auto& camlist = ctx.cameras;
				camlist.erase(remove_if(camlist.begin(), camlist.end(),
					[targetObj](Camera* cam) {
						return cam->gameObject == targetObj;
					}),
					camlist.end());

				//UIComponents에서도 제거
				auto& uilist = ctx.uiComponents;
				uilist.erase(remove_if(uilist.begin(), uilist.end(),
					[targetObj](UIComponent* ui) {
						return ui->gameObject == targetObj;
					}),
					uilist.end());

				//부모 자식 관계 정리
				Transform* targetTr = targetObj->GetComponent<Transform>();
				if (targetTr && targetTr->parent != nullptr) {
					auto& siblings = targetTr->parent->children;
					siblings.erase(remove(siblings.begin(), siblings.end(), targetTr), siblings.end());
				}

				//Hierarchy에서 제거
				auto& hierarchy = ctx.Hierarchy;
				hierarchy.erase(remove_if(hierarchy.begin(), hierarchy.end(),
					[targetObj](const unique_ptr<Object>& obj) { return obj.get() == targetObj; }),
					hierarchy.end());
			}
			ctx.pendingDestroyObjects.clear();
		}

		//화면 렌더링
		DrawScene(window);
	}

	/////////////////////////루프 종료/////////////////////////
	//리소스 해제
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
	if (!ctx) return;
	
	if (action == GLFW_PRESS) ctx->inputManager.SetKey(key, true);
	else if (action == GLFW_RELEASE) ctx->inputManager.SetKey(key, false);
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
	if (!ctx) return;

	if (action == GLFW_PRESS) ctx->inputManager.SetKey(button, true);
	else if (action == GLFW_RELEASE) ctx->inputManager.SetKey(button, false);
}

void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
	AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
	if (!ctx) return;

	//마우스 좌표를 OpenGL 좌표계로 변환
	int width, height;
	glfwGetWindowSize(window, &width, &height);

	float glX = (xpos / width) * 2.0f - 1.0f;
	float glY = 1.0f - (ypos / height) * 2.0f; //Y축 반전
	ctx->inputManager.SetMousePosition(glX, glY);
}

void InputProcess(GLFWwindow* window)
{
	AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));

	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, GL_TRUE);
	}
	/*else if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, GL_TRUE);
	}*/
}

void DrawScene(GLFWwindow* window)
{
	AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));

	//버퍼 초기화
	/*glClearColor(ctx->bgColor.r, ctx->bgColor.g, ctx->bgColor.b, ctx->bgColor.a);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);*/

	// 1. 불투명 / 반투명 렌더링 큐 분리 (서브메시 혼합 오브젝트 지원)
	vector<Object*> opaqueQueue;
	vector<Object*> transparentQueue;
	opaqueQueue.reserve(ctx->Hierarchy.size());

	for (auto& obj : ctx->Hierarchy) {
		if (!obj->isValid) continue;

		MeshRenderer3D* mr = obj->GetComponent<MeshRenderer3D>();
		if (mr) {
			if (mr->HasOpaqueMaterial()) opaqueQueue.push_back(obj.get());
			if (mr->HasTransparentMaterial()) transparentQueue.push_back(obj.get());
		}
		else {
			opaqueQueue.push_back(obj.get());
		}
	}

	//활성화 되어 있는 카메라 추출
	vector<Camera*> activeCameras;
	for (Camera* cam : ctx->cameras) {
		if (cam && cam->gameObject && cam->gameObject->isValid) activeCameras.push_back(cam);
	}

	//카메라가 없을때 배경색으로 화면 초기화 후 버퍼 스왑
	if (activeCameras.empty()) {
		glClearColor(ctx->bgColor.r, ctx->bgColor.g, ctx->bgColor.b, ctx->bgColor.a);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glfwSwapBuffers(window);
		return;
	}

	//카메라 우선순위에 따라 정렬
	stable_sort(activeCameras.begin(), activeCameras.end(), [](Camera* a, Camera* b) {
		return a->priority < b->priority;
	});

	// 각 카메라 시점별 렌더링
	for (Camera* cam : activeCameras) {
		int vpX = static_cast<GLint>(cam->viewportRect.x * screenSize.width);
		int vpY = static_cast<GLint>(cam->viewportRect.y * screenSize.height);
		int vpW = static_cast<GLsizei>(cam->viewportRect.z * screenSize.width);
		int vpH = static_cast<GLsizei>(cam->viewportRect.w * screenSize.height);

		if (vpW <= 0 || vpH <= 0) continue;

		cam->aspectRatio = static_cast<float>(vpW) / static_cast<float>(vpH);

		glViewport(vpX, vpY, vpW, vpH);

		glEnable(GL_SCISSOR_TEST);
		glScissor(vpX, vpY, vpW, vpH);

		GLbitfield clearFlags = 0;
		if (cam->clearColorBuffer) {
			glClearColor(cam->backgroundColor.r, cam->backgroundColor.g, cam->backgroundColor.b, cam->backgroundColor.a);
			clearFlags |= GL_COLOR_BUFFER_BIT;
		}
		if (cam->clearDepthBuffer) {
			clearFlags |= GL_DEPTH_BUFFER_BIT;
		}
		if (clearFlags != 0) glClear(clearFlags);

		glDisable(GL_SCISSOR_TEST);

		// Pass 0: ctx에 스카이박스 마테리얼이 등록되어 있으면 가장 먼저 배경으로 렌더링
		if (ctx->skybox != nullptr && cam->clearColorBuffer && !cam->isOrthographic) {
			static GLuint skyVAO = 0, skyVBO = 0;
			if (skyVAO == 0) {
				const float skyVertices[] = {
					-1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f, -1.0f, -1.0f,
					 1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,  1.0f, -1.0f,
					-1.0f, -1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f, -1.0f,
					-1.0f,  1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,  1.0f,
					 1.0f, -1.0f, -1.0f,  1.0f, -1.0f,  1.0f,  1.0f,  1.0f,  1.0f,
					 1.0f,  1.0f,  1.0f,  1.0f,  1.0f, -1.0f,  1.0f, -1.0f, -1.0f,
					-1.0f, -1.0f,  1.0f, -1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,
					 1.0f,  1.0f,  1.0f,  1.0f, -1.0f,  1.0f, -1.0f, -1.0f,  1.0f,
					-1.0f,  1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f,  1.0f,  1.0f,
					 1.0f,  1.0f,  1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f, -1.0f,
					-1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,
					 1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f
				};
				glGenVertexArrays(1, &skyVAO);
				glGenBuffers(1, &skyVBO);
				glBindVertexArray(skyVAO);
				glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
				glBufferData(GL_ARRAY_BUFFER, sizeof(skyVertices), skyVertices, GL_STATIC_DRAW);
				glEnableVertexAttribArray(0);
				glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
				glBindVertexArray(0);
			}

			glDepthMask(GL_FALSE);
			glDepthFunc(GL_LEQUAL);
			glDisable(GL_CULL_FACE);

			// 마테리얼에 저장된 셰이더 프로그램 바인딩 및 모든 유니폼(sunDir, skyTint 등) 자동 전송
			ctx->skybox->Use();

			static GLuint cachedSkyProgram = 0;
			static GLint skyViewLoc = -1;
			static GLint skyProjLoc = -1;
			GLuint skyProg = ctx->skybox->shaderProgram;
			if (cachedSkyProgram != skyProg) {
				cachedSkyProgram = skyProg;
				skyViewLoc = glGetUniformLocation(skyProg, "view");
				skyProjLoc = glGetUniformLocation(skyProg, "proj");
			}

			if (skyViewLoc != -1) glUniformMatrix4fv(skyViewLoc, 1, GL_FALSE, value_ptr(cam->GetViewMatrix()));
			if (skyProjLoc != -1) glUniformMatrix4fv(skyProjLoc, 1, GL_FALSE, value_ptr(cam->GetProjectionMatrix()));

			glBindVertexArray(skyVAO);
			glDrawArrays(GL_TRIANGLES, 0, 36);
			glBindVertexArray(0);

			glEnable(GL_CULL_FACE);
			glDepthFunc(GL_LESS);
			glDepthMask(GL_TRUE);
		}

		// Pass A: 불투명 오브젝트/서브메시 렌더링
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glDisable(GL_BLEND);
		glDepthMask(GL_TRUE);

		for (Object* obj : opaqueQueue) {
			if (!obj->isValid) continue;
			MeshRenderer3D* mr = obj->GetComponent<MeshRenderer3D>();
			if (mr) mr->renderPassFilter = 1;
			obj->Render(cam);
			if (mr) mr->renderPassFilter = 0;
		}

		// Pass B: 반투명 서브메시/오브젝트 렌더링
		if (!transparentQueue.empty()) {
			Transform* camTr = cam->gameObject->GetComponent<Transform>();
			if (camTr) {
				vec3 camPos = camTr->worldPosition;
				sort(transparentQueue.begin(), transparentQueue.end(),
					[&camPos](Object* a, Object* b) {
						Transform* trA = a->GetComponent<Transform>();
						Transform* trB = b->GetComponent<Transform>();
						if (!trA || !trB) return false;
						vec3 diffA = trA->worldPosition - camPos;
						vec3 diffB = trB->worldPosition - camPos;
						return dot(diffA, diffA) > dot(diffB, diffB);
					});
			}

			// 1단계 (Depth Pre-Pass): 색상 출력은 끄고 가장 앞쪽 표면의 깊이만 Z-Buffer에 기록
			glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
			glDepthMask(GL_TRUE);
			glDisable(GL_BLEND);

			for (Object* obj : transparentQueue) {
				if (!obj->isValid) continue;
				MeshRenderer3D* mr = obj->GetComponent<MeshRenderer3D>();
				if (mr) mr->renderPassFilter = 2;
				obj->Render(cam);
				if (mr) mr->renderPassFilter = 0;
			}

			// 2단계 (Color Pass): 1단계에서 기록된 최전면 깊이와 일치하는 픽셀만 알파 블렌딩
			glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			glDepthFunc(GL_LEQUAL);
			glDepthMask(GL_FALSE);
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

			for (Object* obj : transparentQueue) {
				if (!obj->isValid) continue;
				MeshRenderer3D* mr = obj->GetComponent<MeshRenderer3D>();
				if (mr) mr->renderPassFilter = 2;
				obj->Render(cam);
				if (mr) mr->renderPassFilter = 0;
			}

			// 다음 카메라 및 다음 프레임을 위해 상태 복구
			glDepthFunc(GL_LESS);
			glDepthMask(GL_TRUE);
			glDisable(GL_BLEND);
		}
	}

	// 3D 카메라 루프가 모두 끝난 뒤 최상단 2D UI 렌더링
	glViewport(0, 0, screenSize.width, screenSize.height);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	mat4 uiProj = ortho(0.0f, static_cast<float>(screenSize.width), 0.0f, static_cast<float>(screenSize.height));

	stable_sort(ctx->uiComponents.begin(), ctx->uiComponents.end(),
		[](UIComponent* a, UIComponent* b) { return a->layer < b->layer; });

	for (UIComponent* ui : ctx->uiComponents) {
		if (ui && ui->gameObject && ui->gameObject->isValid) {
			ui->RenderUI(uiProj);
		}
	}

	glDisable(GL_BLEND);
	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);

	//버퍼 스왑
	glfwSwapBuffers(window);
}