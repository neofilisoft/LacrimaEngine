# Lacrima Engine - คู่มือการใช้งานเอนจิน (Engine User Manual)

เอกสารฉบับนี้เป็นคู่มือแนะนำการใช้งาน สถาปัตยกรรม และแนวทางการพัฒนาเกมด้วย **Lacrima Engine** (C++20 / Vulkan 1.4 / Data-Oriented Sparse-Set ECS)

---

## สารบัญ (Table of Contents)
1. [ภาพรวมสถาปัตยกรรมเอนจิน (Architecture Overview)](#1-ภาพรวมสถาปัตยกรรมเอนจิน)
2. [ความต้องการของระบบและการติดตั้ง (Prerequisites & Building)](#2-ความต้องการของระบบและการติดตั้ง)
3. [คู่มือการใช้งาน Editor (LacrimaEditor Guide)](#3-คู่มือการใช้งาน-editor)
4. [การพัฒนาเกมแบบ Code-First (Code-First Development Workflow)](#4-การพัฒนาเกมแบบ-code-first)
5. [ระบบกราฟิกและการเรนเดอร์ (Rendering & Visuals)](#5-ระบบกราฟิกและการเรนเดอร์)
6. [ระบบฟิสิกส์และการนำทาง (Physics & AI Navigation)](#6-ระบบฟิสิกส์และการนำทาง)
7. [ระบบเสียงและระบบสคริปต์ (Audio & Scripting)](#7-ระบบเสียงและระบบสคริปต์)
8. [การแพ็กเกจเกมและการใช้งาน Cooker (Packaging & Cooking)](#8-การแพ็กเกจเกมและการใช้งาน-cooker)

---

## 1. ภาพรวมสถาปัตยกรรมเอนจิน

Lacrima Engine ถูกออกแบบตามหลักการ **Pay-Only-For-What-You-Use** และ **Data-Oriented Design (DOD)** แยกชั้นของโมดูลอิสระ:

```text
source/
├── engine/
│   ├── core/         # Memory, JobSystem, Logging, Serialization, Reflection, Math
│   ├── physics/      # Jolt 3D Physics (CharacterVirtual, RigidBody) + Box2D 2D
│   ├── renderer/     # Vulkan 1.4 Dynamic Rendering, Mesh Pipeline, CSM Shadows
│   ├── simulation/   # Sparse-Set ECS World, Systems, 3D Streaming, SpringArm
│   ├── audio/        # Miniaudio Subsystem (3D Spatial Sound)
│   ├── scripting/    # Lua / Sol2 Integration
│   └── editor/       # ImGui Tooling, Viewport, Gizmos, Outliner, Inspector
├── tools/
│   ├── editor/       # Standalone LacrimaEditor Application main.cpp
│   └── cooker/       # Asset Cooker & VFS Packager main.cpp
└── modules/          # Gameplay modules (เช่น lifesim, autonomy)
```

### จุดเด่นเชิงโครงสร้าง
- **Sparse-Set ECS (`SimulationWorld`)**: เก็บ Component แบบ Dense Array ในหน่วยความจำต่อเนื่อง ทำให้ CPU L1/L2 Cache Hit สูงสุด
- **Dual-World PIE (Play-In-Editor)**: แยกโลกขณะแก้ไข (`m_editorWorld`) และโลกขณะจำลอง (`m_runtimeWorld`) ออกจากกันด้วย Deep Clone ป้องกันข้อมูลฉากเสียหายเมื่อกดหยุดเกม
- **Vulkan 1.4 Core**: เรนเดอร์ด้วย Dynamic Rendering และ Explicit Synchronization ปราศจาก RenderPass overhead แบบเก่า

---

## 2. ความต้องการของระบบและการติดตั้ง

### ความต้องการของระบบ (Prerequisites)
- **ระบบปฏิบัติการ**: Windows 10/11 (64-bit) หรือ Linux
- **คอมไพเลอร์**: C++20 Compliant (MSVC v143+ ใน Visual Studio 2022 หรือ GCC 12+ / Clang 15+)
- **Build System**: CMake 3.24 ขึ้นไป และ Ninja Build System
- **กราฟิกการ์ด**: รองรับ Vulkan 1.3 / 1.4 พร้อมติดตั้ง Vulkan SDK

### ขั้นตอนการคอมไพล์ผ่าน CMake (Command Line)

```powershell
# 1. สร้างโฟลเดอร์สำหรับบิลด์และ Configure โปรเจกต์
cmake -S . -B out/build -G Ninja -DCMAKE_BUILD_TYPE=Debug

# 2. คอมไพล์เอนจินและเครื่องมือ Editor
cmake --build out/build --target LacrimaEditor --config Debug -j8

# 3. รัน Unit Tests เพื่อทดสอบความถูกต้องของระบบ
cmake --build out/build --target test_core test_physics test_simulation test_renderer
ctest --test-dir out/build --output-on-failure
```

---

## 3. คู่มือการใช้งาน Editor

เมื่อเปิดรัน `LacrimaEditor.exe` จะพบกับหน้าต่างการทำงานหลักที่ประกอบด้วย 4 ส่วน:

### 3.1 การควบคุม Viewport และกล้อง (3D Viewport)
- **การหมุนมุมกล้อง**: คลิกขวาเมาส์ (RMB) ค้างไว้แล้วลาก เพื่อ Orbit / Look รอบฉาก
- **การเลื่อนตำแหน่งกล้อง**: กดปุ่ม W, A, S, D ขณะคลิกขวาเมาส์ค้างไว้
- **การซูม**: เลื่อน Scroll Wheel ของเมาส์

### 3.2 เครื่องมือ 3D Transform Gizmos (ImGuizmo)
สามารถคลิกเลือก Entity ในฉาก แล้วกดปุ่มคีย์ลัดเพื่อเปลี่ยนโหมด Gizmo:
- **Q**: โหมด Select (ซ่อน Gizmo)
- **W**: โหมด Translate (เลื่อนตำแหน่งแกน X, Y, Z)
- **E**: โหมด Rotate (หมุนตามแกน Pitch, Yaw, Roll)
- **R**: โหมด Scale (ปรับขนาดสัดส่วน)
- **Spacebar / Toggle**: สลับระหว่าง Local Space และ World Space
- **Grid Snapping**: เปิด/ปิดการล็อกสแน็ปตามระยะ Grid ในแท็บ Viewport

### 3.3 แถบควบคุม PIE (Play-In-Editor Toolbar)
- **Play (▶)**: ทำการ Clone จำลอง `m_editorWorld` เข้าสู่ `m_runtimeWorld` และเริ่มรันฟิสิกส์กับระบบเกมแบบ Real-time
- **Pause (⏸)**: หยุดการจำลองชั่วคราวเพื่อสำรวจค่าต่างๆ ใน Inspector
- **Step (⏯)**: ขยับการจำลองไปข้างหน้าทีละ 1 เฟรม (Fixed Delta Time) เพื่อตรวจเช็คบั๊ก
- **Stop (⏹)**: สิ้นสุดการเล่น คืนค่าสภาพฉากเดิมกลับสู่สถานะก่อนกด Play 100%

### 3.4 Outliner และ Inspector
- **Outliner**: แสดงลำดับชั้น Entity Tree ในฉาก สามารถค้นหาและเลือก Entity ได้
- **Inspector**: ตรวจสอบและแก้ไขค่า Properties ของแต่ละ Component (Transform, Mesh, SpringArm, Physics, Light) แบบสดๆ

---

## 4. การพัฒนาเกมแบบ Code-First

Lacrima ถูกสร้างขึ้นมาให้เขียนโค้ดเพียวๆ ได้แบบ Bevy หรือ LÖVE โดยไม่จำเป็นต้องเปิด Editor:

### ตัวอย่างการสร้างแอปพลิเคชันเกม (`main.cpp`)

```cpp
#include "core/memory/MemoryTracker.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/spatial/TransformComponent.h"
#include "renderer/vulkan/VulkanRenderer.h"

using namespace lacrima;

int main()
{
    // 1. กำหนดค่าจำลองโลก ECS
    sim::SimulationWorld world;

    // 2. สร้าง Entity และผูก Component
    core::Entity player = world.CreateEntity();
    
    auto* transform = world.AddComponent<sim::TransformComponent>(player);
    transform->position = glm::vec3(0.0f, 1.0f, 0.0f);
    transform->scale = glm::vec3(1.0f);

    // 3. วนลูปเกม (Main Game Loop)
    const float fixedDeltaTime = 1.0f / 60.0f;
    bool isRunning = true;

    while (isRunning)
    {
        // อัปเดตตรรกะและฟิสิกส์ของโลก
        world.Step(fixedDeltaTime);

        // ดึงข้อมูลไปเรนเดอร์ผ่าน VulkanRenderer
        // ...
    }

    return 0;
}
```

### การบันทึกและโหลดเกม (Save & Load System)
- เอนจินมีระบบ `SaveGameManager` ผสานกับ **Zstandard (ZSTD) Compression** บันทึก Snapshot ของโลกออกมาเป็น Binary ได้อย่างปลอดภัย รองรับ Schema Migration:
  ```cpp
  world.SaveToFile("Saves/Slot1.sav");
  world.LoadFromFile("Saves/Slot1.sav");
  ```

---

## 5. ระบบกราฟิกและการเรนเดอร์

### การโหลดโมเดล 3D (3D Meshes)
- เอนจินรองรับไฟล์ **glTF 2.0 (`.gltf` / `.glb`)** เป็นมาตรฐานหลักผ่าน `tinygltf` และมี `assimp` รองรับไฟล์นามสกุลอื่นๆ
- อัปโหลดเข้า GPU ผ่าน Staging Buffer และจัดการผ่าน `MeshRegistry`

### ระบบแอนิเมชันและโครงกระดูก (3D Skeletal Animation)
- **`SkeletalMeshComponent`**: ผูกโมเดลเข้ากับกระดูก (`Skeleton`)
- **GPU Vertex Skinning**: คำนวณใน Vertex Shader (`skinned_mesh.vert`) ส่ง Bone Palette (สูงสุด 128 ท่อน) ผ่าน UBO/SSBO
- **1D BlendSpace (`AnimBlender`)**: ผสมท่าทางเคลื่อนไหว เช่น เปลี่ยนผ่านระหว่าง Idle -> Walk -> Run ตามความเร็วตัวละคร

### แสงและเงา Cascaded Shadow Maps (CSM)
- รองรับ **Directional Sunlight Shadow 4 Cascades** ด้วยเทคนิค Practical Logarithmic Split
- กรองขอบเงานุ่มด้วย **3x3 PCF Filter (Percentage Closer Filtering)** ใน PBR Shader ขจัดปัญหาเงาแตก (Shadow Acne) ด้วย Slope-scaled Bias

### ระบบสตรีมมิ่งฉาก 3D (`WorldStreamer`)
- แบ่งพื้นที่โลกออกเป็นตาราง Chunk ขนาด **64m x 64m**
- โหลดและคืนหน่วยความจำเบื้องหลังแบบ Asynchronous ผ่าน `JobSystem` ตามพิกัดกล้อง พร้อมคำนวณ **Frustum Culling** คัดเฉพาะ Chunk ที่อยู่ในระยะสายตา

---

## 6. ระบบฟิสิกส์และการนำทาง

### Jolt 3D Physics Integration
- **`JoltCharacterVirtual`**: แคปซูลควบคุมตัวละคร รองรับ:
  - การตรวจจับการแตะพื้น (`IsOnGround()`)
  - การเดินขึ้นบันได/สิ่งกีดขวางเตี้ยๆ (`Step-up` สูงสุด 0.3 เมตร)
  - การไต่ทางลาดชัน (รองรับความชันสูงสุด 45 องศา)
  - แรงโน้มถ่วงและการกระโดด
- **Spring Arm System (`SpringArmComponent`)**: แขนกล้องบุคคลที่สามที่ยิง Sphere Cast ตรวจสอบสิ่งกีดขวางแบบ Real-time เพื่อดึงกล้องเข้ามา ป้องกันมุมกล้องทะลุกำแพง

### Recast / Detour Navigation (AI Pathfinding)
- สร้าง NavMesh บนเรขาคณิต 3D ในฉาก
- ค้นหาเส้นทางเดินของศัตรู/NPC แบบ A* หลบหลีกสิ่งกีดขวาง

---

## 7. ระบบเสียงและระบบสคริปต์

### Miniaudio 3D Spatial Audio
- รองรับไฟล์เสียงรูปแบบ WAV, OGG, FLAC
- คำนวณระยะทาง เสียงสะท้อน และมิติทิศทาง 3 มิติ (3D Attenuation / Panning) ตามตำแหน่ง Entity ในโลก

### Lua Scripting
- รองรับการเขียน Script ควบคุมการทำงานของเกมผ่านภาษา Lua (Sol2 Binding) เพื่อให้แก้ไข Logic โดยไม่ต้องคอมไพล์โค้ด C++ ใหม่

---

## 8. การแพ็กเกจเกมและการใช้งาน Cooker

เมื่อพัฒนาเกมเสร็จสิ้น สามารถแปลง Asset ให้อยู่ในรูปแบบ Optimized Binary ผ่าน `LacrimaCooker`:

```powershell
# รันเครื่องมือแปลง Asset ทั้งหมดลง Content Directory
./out/build/source/tools/cooker/LacrimaCooker.exe --input Assets --output Content/Packed
```

- **Shader Compilation**: แปลง GLSL ทั้งหมดเป็น SPIR-V bytecode (`.spv`)
- **Texture Compression**: จัดเก็บรูปแบบสำหรับ Vulkan
- **Mesh Optimization**: จัดเรียง Vertex Cache ให้เหมาะกับการประมวลผลของ GPU