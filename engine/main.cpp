#include "Engine.h"
#include "Sphere.h"
#include "PhysicsSystem.h"
#include "Vertices.h"
#include "OrbitComponent.h"
#include "EntityFactory.h"

int main()
{
    Verticese ver;
    Engine e(1920, 1080, "SANC");

    Scene scene;
    e.initEverything(scene);

    Shader& mainShader = e.GetMainShader();

    // Shared geometry
    Mesh cubeMesh;
    cubeMesh.Initc(ver.cubeVertices, ver.cubeIndices);

    Mesh sphereMesh;
    std::vector<float>        sphereVerts   = GenerateSphereVertices(36, 18, 1.0f);
    std::vector<unsigned int> sphereIndices = GenerateSphereIndices(36, 18);
    sphereMesh.Initc(sphereVerts, sphereIndices);

    Mesh rocketMesh;
    std::vector<float>        rvertices;
    std::vector<unsigned int> rindices;
    bool hasRocket = LoadOBJ("Resources/test_rocket.obj", rvertices, rindices);
    if (hasRocket) {
        rocketMesh.Inito(rvertices, rindices);
    }

    // Materials (neutral tones so the Red and Yellow lights show vividly)
    Material groundMaterial;
    groundMaterial.shader      = &mainShader;
    groundMaterial.color       = glm::vec3(0.86f, 0.86f, 0.89f);
    groundMaterial.specularStr = 0.25f;
    groundMaterial.shininess   = 16.0f;

    Material rocketMaterial;
    rocketMaterial.shader      = &mainShader;
    rocketMaterial.color       = glm::vec3(0.92f, 0.92f, 0.95f);
    rocketMaterial.specularStr = 0.65f;
    rocketMaterial.shininess   = 48.0f;

    Material sunMaterial;
    sunMaterial.shader = &mainShader;
    sunMaterial.color  = glm::vec3(0.95f, 0.92f, 0.85f);

    Material planetMaterial;
    planetMaterial.shader = &mainShader;
    planetMaterial.color  = glm::vec3(0.75f, 0.82f, 0.92f);

    // Ground plane
    Entity ground = scene.CreateEntity("Ground");
    scene.meshRenderers[ground]       = MeshRendererComponent{ &cubeMesh, &groundMaterial };
    scene.transforms[ground].position = glm::vec3(0.0f, -0.5f, 0.0f);
    scene.transforms[ground].scale    = glm::vec3(80.0f, 0.5f, 80.0f);
    scene.colliders[ground]           = BoxColliderComponent{ glm::vec3(1.0f) };
    scene.physics[ground].MakeStatic();
    scene.ground = ground;

    // Rocket standing in the center between the Red and Yellow lights
    if (hasRocket) {
        Entity rocket = scene.CreateEntity("Rocket");
        scene.meshRenderers[rocket]       = MeshRendererComponent{ &rocketMesh, &rocketMaterial };
        scene.transforms[rocket].position = glm::vec3(0.0f, 0.0f, 0.0f);
        scene.transforms[rocket].scale    = glm::vec3(2.0f, 2.0f, 2.0f);
    }

    // Sun & orbiting Planet behind the rocket
    Entity sun = scene.CreateEntity("Sun");
    scene.meshRenderers[sun]       = MeshRendererComponent{ &sphereMesh, &sunMaterial };
    scene.transforms[sun].position = glm::vec3(0.0f, 4.5f, -6.0f);
    scene.transforms[sun].scale    = glm::vec3(1.5f, 1.5f, 1.5f);
    scene.physics[sun].MakeStatic();

    Entity planet = scene.CreateEntity("Planet");
    scene.meshRenderers[planet]       = MeshRendererComponent{ &sphereMesh, &planetMaterial };
    scene.transforms[planet].position = glm::vec3(4.5f, 4.5f, -6.0f);
    scene.transforms[planet].scale    = glm::vec3(0.55f, 0.55f, 0.55f);
    scene.orbits[planet]              = OrbitComponent{ sun, 5.0f, 1.0f, 0.0f };

    // ── Real Unity/Unreal-style Light Objects (visible & editable in Hierarchy + Inspector) ──
    Entity redLight = EntityFactory::CreateLight(
        &scene,
        "Red Light",
        LightType::Point,
        glm::vec3(-4.5f, 3.2f, 2.0f),
        glm::vec3(1.0f, 0.1f, 0.1f), // Red
        5.5f,
        24.0f
    );

    EntityFactory::CreateLight(
        &scene,
        "Yellow Light",
        LightType::Point,
        glm::vec3(4.5f, 3.2f, 2.0f),
        glm::vec3(1.0f, 0.9f, 0.1f), // Yellow
        5.5f,
        24.0f
    );

    // Pre-select Red Light so the transform gizmo and color picker are immediately visible
    e.SetSelectedEntity(redLight);

    e.loop(scene);
    return 0;
}
