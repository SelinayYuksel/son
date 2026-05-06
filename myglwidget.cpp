#include "myglwidget.h"

#include <QDebug>
#include <algorithm>
#include <QMouseEvent>
#include <QOpenGLTexture>
#include <QImage>
#include <QFileInfo>
#include <QDir>
#include <QUrl>


MyGLWidget::MyGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

MyGLWidget::~MyGLWidget()
{
    makeCurrent();

    if (platformMesh.VBO) glDeleteBuffers(1, &platformMesh.VBO);
    if (platformMesh.NBO) glDeleteBuffers(1, &platformMesh.NBO);
    if (platformMesh.VAO) glDeleteVertexArrays(1, &platformMesh.VAO);

    if (barrelMesh.VBO) glDeleteBuffers(1, &barrelMesh.VBO);
    if (barrelMesh.NBO) glDeleteBuffers(1, &barrelMesh.NBO);
    if (barrelMesh.VAO) glDeleteVertexArrays(1, &barrelMesh.VAO);
    if (platformMesh.TBO) glDeleteBuffers(1, &platformMesh.TBO);
    if (barrelMesh.TBO) glDeleteBuffers(1, &barrelMesh.TBO);

    delete platformMesh.baseColorTexture;
    delete barrelMesh.baseColorTexture;

    doneCurrent();
}


QMatrix4x4 MyGLWidget::aiToQMatrix(const aiMatrix4x4 &m) const
{
    QMatrix4x4 out(
        m.a1, m.b1, m.c1, m.d1,
        m.a2, m.b2, m.c2, m.d2,
        m.a3, m.b3, m.c3, m.d3,
        m.a4, m.b4, m.c4, m.d4
        );
    return out;
}

void MyGLWidget::setMaterial(const QVector3D &baseColor,
                             const QVector3D &accentColor,
                             float metalness,
                             float shininess,
                             float accentMix)
{
    program.setUniformValue("baseColor", baseColor);
    program.setUniformValue("accentColor", accentColor);
    program.setUniformValue("metalness", metalness);
    program.setUniformValue("shininess", shininess);
    program.setUniformValue("accentMix", accentMix);
}
bool MyGLWidget::findMeshAndNode(const aiScene *scene,
                                 aiNode *node,
                                 const QStringList &meshNames,
                                 const QMatrix4x4 &parentTransform,
                                 MeshData &mesh,
                                 bool &found)
{
    QMatrix4x4 currentTransform = parentTransform * aiToQMatrix(node->mTransformation);

    bool anyMatchedInThisNode = false;

    std::vector<float> collectedVertices;
    std::vector<float> collectedNormals;
    std::vector<float> collectedTexCoords;

    QVector3D minBound( 1e9f,  1e9f,  1e9f);
    QVector3D maxBound(-1e9f, -1e9f, -1e9f);

    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        unsigned int meshIndex = node->mMeshes[i];
        aiMesh *m = scene->mMeshes[meshIndex];

        QString currentName = QString::fromUtf8(m->mName.C_Str());

        bool selected = false;

        for (const QString &wanted : meshNames)
        {
            if (currentName.contains(wanted, Qt::CaseInsensitive))
            {
                selected = true;
                break;
            }
        }

        if (!selected)
            continue;

        anyMatchedInThisNode = true;

        qDebug() << "Bulunan mesh:" << currentName
                 << "node:" << node->mName.C_Str();

        /*
         * MATERIAL / TEXTURE OKUMA
         */
        if (m->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial *mat = scene->mMaterials[m->mMaterialIndex];

            aiColor4D color;

            if (AI_SUCCESS == aiGetMaterialColor(mat, AI_MATKEY_BASE_COLOR, &color))
            {
                mesh.materialBaseColor = QVector3D(color.r, color.g, color.b);

                qDebug() << "Base color bulundu:"
                         << mesh.materialBaseColor;
            }
            else if (AI_SUCCESS == aiGetMaterialColor(mat, AI_MATKEY_COLOR_DIFFUSE, &color))
            {
                mesh.materialBaseColor = QVector3D(color.r, color.g, color.b);

                qDebug() << "Diffuse color bulundu:"
                         << mesh.materialBaseColor;
            }

            aiString texPath;

            bool textureFound = false;

            if (mat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS)
            {
                textureFound = true;
            }
            else if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS)
            {
                textureFound = true;
            }

            if (textureFound && mesh.baseColorTexturePath.isEmpty())
            {
                QString rawPath = QString::fromUtf8(texPath.C_Str());

                /*
                 * GLB içinde gömülü texture varsa rawPath genelde "*0" gibi gelir.
                 * Bu durumda QImage dosya yolu olarak okuyamaz.
                 * İlk aşamada external texture / .gltf + textures klasörü için çalışır.
                 */
                if (rawPath.startsWith("*"))
                {
                    qDebug() << "Embedded GLB texture bulundu ama bu fonksiyon şu an dosya yolu bekliyor:"
                             << rawPath;
                }
                else
                {
                    /*
     * GLTF bazen dosya yolundaki boşlukları %20 olarak verir.
     * QImage ise gerçek dosya sistemi yolunu ister.
     * Örn:
     * Metallic%20Gold_old_Base%20Color.jpg
     * ->
     * Metallic Gold_old_Base Color.jpg
     */
                    rawPath = QUrl::fromPercentEncoding(rawPath.toUtf8());

                    // Windows/Blender kaynaklı ters slash varsa düzelt.
                    rawPath.replace("\\", "/");

                    QFileInfo modelInfo(currentModelPath);
                    QString modelDir = modelInfo.absolutePath();

                    QString resolvedPath;

                    if (QFileInfo(rawPath).isAbsolute())
                    {
                        resolvedPath = rawPath;
                    }
                    else
                    {
                        resolvedPath = QDir(modelDir).absoluteFilePath(rawPath);
                    }

                    mesh.baseColorTexturePath = QDir::cleanPath(resolvedPath);

                    qDebug() << "Texture bulundu raw:"
                             << rawPath;

                    qDebug() << "Texture resolved:"
                             << mesh.baseColorTexturePath;

                    qDebug() << "Texture exists:"
                             << QFileInfo::exists(mesh.baseColorTexturePath);
                }
            }
            else if (!textureFound)
            {
                qDebug() << "Texture bulunamadı mesh:" << currentName;
            }
        }

        /*
         * Barrel / namlu için senin daha önce kullandığın local offset.
         */
        float localYOffset = 0.0f;

        if (currentName.contains("barrel", Qt::CaseInsensitive) ||
            currentName.contains("namlu", Qt::CaseInsensitive)  ||
            currentName.contains("gun", Qt::CaseInsensitive))
        {
            localYOffset = 0.03f;
        }

        /*
         * VERTEX / NORMAL / UV OKUMA
         */
        for (unsigned int f = 0; f < m->mNumFaces; ++f)
        {
            aiFace face = m->mFaces[f];

            for (unsigned int j = 0; j < face.mNumIndices; ++j)
            {
                unsigned int idx = face.mIndices[j];

                aiVector3D v = m->mVertices[idx];

                aiVector3D n(0.0f, 1.0f, 0.0f);

                if (m->HasNormals())
                    n = m->mNormals[idx];

                aiVector3D uv(0.0f, 0.0f, 0.0f);

                if (m->HasTextureCoords(0))
                    uv = m->mTextureCoords[0][idx];

                float vx = v.x;
                float vy = v.y + localYOffset;
                float vz = v.z;

                collectedVertices.push_back(vx);
                collectedVertices.push_back(vy);
                collectedVertices.push_back(vz);

                collectedNormals.push_back(n.x);
                collectedNormals.push_back(n.y);
                collectedNormals.push_back(n.z);

                /*
                 * Eğer loadModel içinde aiProcess_FlipUVs varsa uv.y kullan.
                 * Eğer aiProcess_FlipUVs yoksa burada 1.0f - uv.y kullanman gerekebilir.
                 */
                collectedTexCoords.push_back(uv.x);
                collectedTexCoords.push_back(uv.y);

                minBound.setX(std::min(minBound.x(), vx));
                minBound.setY(std::min(minBound.y(), vy));
                minBound.setZ(std::min(minBound.z(), vz));

                maxBound.setX(std::max(maxBound.x(), vx));
                maxBound.setY(std::max(maxBound.y(), vy));
                maxBound.setZ(std::max(maxBound.z(), vz));
            }
        }
    }

    if (anyMatchedInThisNode)
    {
        mesh.vertices = collectedVertices;
        mesh.normals = collectedNormals;
        mesh.texCoords = collectedTexCoords;

        mesh.vertexCount = static_cast<int>(mesh.vertices.size() / 3);
        mesh.ready = false;

        mesh.minBound = minBound;
        mesh.maxBound = maxBound;
        mesh.center = (mesh.minBound + mesh.maxBound) * 0.5f;

        mesh.nodeTransform = currentTransform;

        found = true;
        return true;
    }

    for (unsigned int c = 0; c < node->mNumChildren; ++c)
    {
        if (findMeshAndNode(scene,
                            node->mChildren[c],
                            meshNames,
                            currentTransform,
                            mesh,
                            found))
        {
            return true;
        }
    }

    return false;
}


bool MyGLWidget::extractMeshFromNode(const aiScene *scene,
                                     aiNode *node,
                                     const QStringList &meshNames,
                                     const QMatrix4x4 &parentTransform,
                                     MeshData &mesh)
{
    bool found = false;
    return findMeshAndNode(scene, node, meshNames, parentTransform, mesh, found);
}

bool MyGLWidget::loadModel(const QString &fullModelPath)
{
    currentModelPath = fullModelPath;

    Assimp::Importer importer;

    const aiScene *scene = importer.ReadFile(
        fullModelPath.toStdString(),
        aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_JoinIdenticalVertices |
            aiProcess_FlipUVs
        );

    if (!scene || !scene->HasMeshes() || !scene->mRootNode)
    {
        qDebug() << "Model yüklenemedi:" << fullModelPath;
        qDebug() << "Assimp hata:" << importer.GetErrorString();
        return false;
    }

    qDebug() << "Model başarıyla yüklendi:" << fullModelPath;
    qDebug() << "Mesh sayısı:" << scene->mNumMeshes;
    qDebug() << "Material sayısı:" << scene->mNumMaterials;

    if (!extractMeshFromNode(scene,
                             scene->mRootNode,
                             {"platform", "base", "body", "turretbase"},
                             QMatrix4x4(),
                             platformMesh))
    {
        qDebug() << "Platform mesh bulunamadı.";
        return false;
    }

    if (!extractMeshFromNode(scene,
                             scene->mRootNode,
                             {"namlu", "barrel", "gun"},
                             QMatrix4x4(),
                             barrelMesh))
    {
        qDebug() << "Barrel mesh bulunamadı.";
        return false;
    }

    platformBaseTransform = platformMesh.nodeTransform;

    barrelRelativeTransform =
        platformBaseTransform.inverted() * barrelMesh.nodeTransform;

    /*
     * Senin mevcut model hizana göre kullandığın offset.
     * Texture desteğiyle ilgisi yok, hareket/pivot hizası için kalabilir.
     */
    barrelRelativeTransform.translate(0.0f, 0.38f, 0.0f);

    QVector3D pMin = platformMesh.nodeTransform.map(platformMesh.minBound);
    QVector3D pMax = platformMesh.nodeTransform.map(platformMesh.maxBound);

    QVector3D bMin = barrelMesh.nodeTransform.map(barrelMesh.minBound);
    QVector3D bMax = barrelMesh.nodeTransform.map(barrelMesh.maxBound);

    QVector3D overallMin(
        std::min(pMin.x(), bMin.x()),
        std::min(pMin.y(), bMin.y()),
        std::min(pMin.z(), bMin.z())
        );

    QVector3D overallMax(
        std::max(pMax.x(), bMax.x()),
        std::max(pMax.y(), bMax.y()),
        std::max(pMax.z(), bMax.z())
        );

    QVector3D overallSize = overallMax - overallMin;

    float maxDim = std::max({
        overallSize.x(),
        overallSize.y(),
        overallSize.z()
    });

    globalScale = (maxDim > 0.0001f) ? (3.2f / maxDim) : 1.0f;

    qDebug() << "platformBaseTransform =" << platformBaseTransform;
    qDebug() << "barrelRelativeTransform =" << barrelRelativeTransform;
    qDebug() << "globalScale =" << globalScale;

    qDebug() << "Platform texture path =" << platformMesh.baseColorTexturePath;
    qDebug() << "Barrel texture path =" << barrelMesh.baseColorTexturePath;

    modelLoaded = true;
    update();

    return true;
}

void MyGLWidget::setupMesh(MeshData &mesh)
{
    if (mesh.ready)
        return;

    glGenVertexArrays(1, &mesh.VAO);
    glGenBuffers(1, &mesh.VBO);
    glGenBuffers(1, &mesh.NBO);
    glGenBuffers(1, &mesh.TBO);

    glBindVertexArray(mesh.VAO);

    // Vertex positions -> location 0
    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(float)),
                 mesh.vertices.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(0);

    // Normals -> location 1
    glBindBuffer(GL_ARRAY_BUFFER, mesh.NBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh.normals.size() * sizeof(float)),
                 mesh.normals.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(1);

    // Texture coordinates / UV -> location 2
    glBindBuffer(GL_ARRAY_BUFFER, mesh.TBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh.texCoords.size() * sizeof(float)),
                 mesh.texCoords.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Texture dosyasını OpenGL texture olarak yükle
    loadTextureForMesh(mesh);

    mesh.ready = true;
}
void MyGLWidget::loadTextureForMesh(MeshData &mesh)
{
    if (mesh.baseColorTexture || mesh.baseColorTexturePath.isEmpty())
        return;

    QImage image(mesh.baseColorTexturePath);

    if (image.isNull())
    {
        qDebug() << "Texture image okunamadı:" << mesh.baseColorTexturePath;
        return;
    }

    image = image.convertToFormat(QImage::Format_RGBA8888).mirrored();

    mesh.baseColorTexture = new QOpenGLTexture(image);
    mesh.baseColorTexture->setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
    mesh.baseColorTexture->setMagnificationFilter(QOpenGLTexture::Linear);
    mesh.baseColorTexture->setWrapMode(QOpenGLTexture::Repeat);

    qDebug() << "Texture yüklendi:" << mesh.baseColorTexturePath;
}
void MyGLWidget::initializeGL()
{
    initializeOpenGLFunctions();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_MULTISAMPLE);
        program.addShaderFromSourceCode(QOpenGLShader::Vertex,
                                        R"(#version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aNormal;
    layout(location = 2) in vec2 aTexCoord;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    out vec3 FragPos;
    out vec3 Normal;
    out vec2 TexCoord;

    void main()
    {
        FragPos = vec3(model * vec4(aPos, 1.0));
        Normal = mat3(transpose(inverse(model))) * aNormal;
        TexCoord = aTexCoord;
        gl_Position = projection * view * vec4(FragPos, 1.0);
    }
    )");

    program.addShaderFromSourceCode(QOpenGLShader::Fragment,
                                    R"(#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform vec3 viewPos;

uniform vec3 lightPos1;
uniform vec3 lightColor1;

uniform vec3 lightPos2;
uniform vec3 lightColor2;

uniform vec3 baseColor;
uniform vec3 accentColor;
uniform float metalness;
uniform float shininess;
uniform float accentMix;
uniform vec3 materialBaseColor;
uniform sampler2D baseColorMap;
uniform bool hasBaseColorMap;

void main()
{
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);

    // Ana renk
    vec3 albedo = materialBaseColor;

    if (hasBaseColorMap)
    {
        vec4 texColor = texture(baseColorMap, TexCoord);

    /*
     * Texture dosyaları genelde sRGB görünür.
     * Şimdilik direkt kullanıyoruz.
     * pow(texColor.rgb, vec3(2.2)) görüntüyü fazla koyulaştırıyordu.
     */
    albedo = texColor.rgb;
}
    if (hasBaseColorMap)
    {
        vec4 texColor = texture(baseColorMap, TexCoord);
        albedo = pow(texColor.rgb, vec3(2.2));
    }

    // Ortam ışığı
    vec3 ambient = albedo * 0.18;

    // Key light
    vec3 L1 = normalize(lightPos1 - FragPos);
    float NdotL1 = max(dot(N, L1), 0.0);
    vec3 diffuse1 = albedo * lightColor1 * NdotL1 * 0.95;

    vec3 H1 = normalize(L1 + V);
    float specPow1 = mix(28.0, 140.0, metalness);
    float spec1 = pow(max(dot(N, H1), 0.0), specPow1);
    vec3 specColor1 = mix(vec3(0.32), albedo, metalness * 0.70);
    vec3 specular1 = spec1 * specColor1 * 0.85;

    // Fill / rim light
    vec3 L2 = normalize(lightPos2 - FragPos);
    float NdotL2 = max(dot(N, L2), 0.0);
    vec3 diffuse2 = albedo * lightColor2 * NdotL2 * 0.50;

    vec3 H2 = normalize(L2 + V);
    float specPow2 = mix(18.0, 90.0, metalness);
    float spec2 = pow(max(dot(N, H2), 0.0), specPow2);
    vec3 specColor2 = mix(vec3(0.28), albedo, metalness * 0.55);
    vec3 specular2 = spec2 * specColor2 * 0.45;

    // Fake studio environment reflection
    vec3 R = reflect(-V, N);
    float upMask = clamp(R.y * 0.5 + 0.5, 0.0, 1.0);
    float horizonMask = pow(1.0 - abs(R.y), 2.0);

    vec3 skyColor     = vec3(0.18, 0.20, 0.23);
    vec3 horizonColor = vec3(0.30, 0.28, 0.24);
    vec3 groundColor  = vec3(0.06, 0.06, 0.07);

    vec3 envColor = mix(groundColor, skyColor, upMask);
    envColor = mix(envColor, horizonColor, horizonMask * 0.30);

    float fresnel = pow(1.0 - max(dot(V, N), 0.0), 4.0);
    vec3 reflection = envColor * fresnel * metalness * 0.70;

    // Hafif kenar vurgusu
    vec3 edgeTint = vec3(0.75, 0.76, 0.78) * fresnel * 0.12;

    vec3 color = ambient + diffuse1 + diffuse2 + specular1 + specular2 + reflection + edgeTint;

    // Hafif alt gölgelendirme
    float bottomDark = smoothstep(-0.9, 0.15, N.y);
    color *= mix(0.82, 1.0, bottomDark);

    // Tonemap + gamma benzeri düzeltme
    color = color / (color + vec3(0.55));
    color = pow(color, vec3(0.90));

    FragColor = vec4(color, 1.0);
}
)");
    if (!program.link())
        qDebug() << "Shader link hatası:" << program.log();
}

void MyGLWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
}

void MyGLWidget::drawMesh(const MeshData &mesh,
                          const QMatrix4x4 &model,
                          const QMatrix4x4 &view,
                          const QMatrix4x4 &projection)
{
    if (!mesh.ready)
        return;

    program.setUniformValue("model", model);
    program.setUniformValue("view", view);
    program.setUniformValue("projection", projection);

    program.setUniformValue("materialBaseColor", mesh.materialBaseColor);

    if (mesh.baseColorTexture)
    {
        glActiveTexture(GL_TEXTURE0);
        mesh.baseColorTexture->bind();
        program.setUniformValue("baseColorMap", 0);
        program.setUniformValue("hasBaseColorMap", true);
    }
    else
    {
        program.setUniformValue("hasBaseColorMap", false);
    }

    glBindVertexArray(mesh.VAO);
    glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
    glBindVertexArray(0);

    if (mesh.baseColorTexture)
    {
        mesh.baseColorTexture->release();
    }
}
void MyGLWidget::paintGL()
{
    glViewport(0, 0, width(), height());
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    glClearColor(0.541f, 0.569f, 0.561f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!modelLoaded)
        return;

    setupMesh(platformMesh);
    setupMesh(barrelMesh);

    QMatrix4x4 view;
    QVector3D cameraPos(0.0f, 1.55f, zoomDistance - 1.2f);
    QVector3D targetPos(0.0f, 0.95f, 0.0f);
    view.lookAt(cameraPos,
                targetPos,
                QVector3D(0.0f, 1.0f, 0.0f));

    QMatrix4x4 projection;
    projection.perspective(45.0f,
                           float(width()) / float(std::max(1, height())),
                           0.1f,
                           100.0f);

    program.bind();

    // Kamera
    program.setUniformValue("viewPos", cameraPos);

    // Işıklar
    program.setUniformValue("lightPos1", QVector3D(3.5f, 6.5f, 4.5f));
    program.setUniformValue("lightColor1", QVector3D(1.35f, 1.30f, 1.20f));

    program.setUniformValue("lightPos2", QVector3D(-4.0f, 2.8f, -3.5f));
    program.setUniformValue("lightColor2", QVector3D(0.55f, 0.60f, 0.70f));
    QMatrix4x4 sceneBase;
    sceneBase.translate(0.0f, 0.22f, 0.0f);
    sceneBase.scale(globalScale);
    // PLATFORM
    QMatrix4x4 platformModel = sceneBase;
    platformModel.rotate(platformYaw, 0.0f, 1.0f, 0.0f);
    platformModel *= platformBaseTransform;


    program.setUniformValue("metalness", 0.85f);
    program.setUniformValue("shininess", 150.0f);
    program.setUniformValue("accentMix", 0.0f);
    drawMesh(platformMesh, platformModel, view, projection);

    // BARREL
    QMatrix4x4 barrelModel = sceneBase;
    barrelModel.rotate(platformYaw, 0.0f, 1.0f, 0.0f);
    barrelModel *= platformBaseTransform;
    barrelModel *= barrelRelativeTransform;
    barrelModel.rotate(barrelPitch, 1.0f, 0.0f, 0.0f);

    program.setUniformValue("metalness", 0.90f);
    program.setUniformValue("shininess", 180.0f);
    program.setUniformValue("accentMix", 0.0f);
    drawMesh(barrelMesh, barrelModel, view, projection);

    program.release();
}
void MyGLWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!mousePressed || !(event->buttons() & Qt::LeftButton))
        return;

    QPoint currentPos = event->pos();
    int dx = currentPos.x() - lastMousePos.x();
    int dy = currentPos.y() - lastMousePos.y();

    float sensitivityX = 0.5f;
    float sensitivityY = 0.4f;

    platformYaw += dx * sensitivityX;
    barrelPitch -= dy * sensitivityY;

    if (barrelPitch > 45.0f)
        barrelPitch = 45.0f;
    if (barrelPitch < -45.0f)
        barrelPitch = -45.0f;

    lastMousePos = currentPos;

    update();
    event->accept();
}
void MyGLWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        mousePressed = true;
        lastMousePos = event->pos();
        setFocus();
    }

    event->accept();
}
void MyGLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        mousePressed = false;
    }

    event->accept();
}
void MyGLWidget::wheelEvent(QWheelEvent *event)
{
    QPoint numDegrees = event->angleDelta();

    if (!numDegrees.isNull())
    {
        zoomDistance -= numDegrees.y() / 120.0f * 0.5f;

        if (zoomDistance < 3.0f)
            zoomDistance = 3.0f;
        if (zoomDistance > 20.0f)
            zoomDistance = 20.0f;

        update();
    }

    event->accept();
}
void MyGLWidget::setRotation(float yaw, float pitch)
{
    platformYaw = yaw;
    barrelPitch = pitch;
    update();
}
