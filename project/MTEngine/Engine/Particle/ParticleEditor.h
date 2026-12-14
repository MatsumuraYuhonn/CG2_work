#pragma once

#include <cstdio>
#include <string>
#include <vector>

#include "MTEngine/Engine/Particle/ParticleEffectSerializer.h"
#include "MTEngine/Engine/Particle/ParticleSystem.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

namespace MTEngine {

    class ParticleEditor {
    public:
        void Initialize(
            ParticleSystem* particleSystem,
            const std::string& filePath,
            const ParticleEffectData& data) {

            particleSystem_ = particleSystem;
            filePath_ = filePath;
            editingData_ = data;
            CopyText(filePathBuffer_, sizeof(filePathBuffer_), filePath_);
            CopyText(nameBuffer_, sizeof(nameBuffer_), editingData_.name);
            CopyText(
                texturePathBuffer_,
                sizeof(texturePathBuffer_),
                editingData_.render.texturePath);
            if (particleSystem_) {
                const std::vector<ParticleSystem::EmitterId> emitterIds =
                    particleSystem_->GetEmitterIds();
                if (!emitterIds.empty()) {
                    selectedEmitterId_ = emitterIds.front();
                }
                const std::vector<ParticleSystem::FieldId> fieldIds =
                    particleSystem_->GetFieldIds();
                if (!fieldIds.empty()) {
                    SelectField(fieldIds.front());
                }
            }
            statusMessage_ = "Particle editor ready";
            statusIsError_ = false;
        }

        bool DrawHierarchy() {
            bool wasInteracted = false;
#ifdef USE_IMGUI
            if (!particleSystem_) {
                ImGui::TextDisabled("ParticleSystem is not available");
                return false;
            }

            if (ImGui::TreeNodeEx(
                "Emitters##ParticleHierarchy",
                ImGuiTreeNodeFlags_DefaultOpen |
                    ImGuiTreeNodeFlags_SpanAvailWidth)) {
                const std::vector<ParticleSystem::EmitterId> emitterIds =
                    particleSystem_->GetEmitterIds();
                for (ParticleSystem::EmitterId emitterId : emitterIds) {
                    const std::string label =
                        "Emitter " + std::to_string(emitterId) +
                        "##HierarchyEmitter" + std::to_string(emitterId);
                    const bool isSelected =
                        !isFieldSelected_ &&
                        selectedEmitterId_ == emitterId;
                    if (ImGui::Selectable(label.c_str(), isSelected)) {
                        SelectEmitter(emitterId);
                        wasInteracted = true;
                    }
                }
                ImGui::TreePop();
            }

            if (ImGui::TreeNodeEx(
                "Fields##ParticleHierarchy",
                ImGuiTreeNodeFlags_DefaultOpen |
                    ImGuiTreeNodeFlags_SpanAvailWidth)) {
                const std::vector<ParticleSystem::FieldId> fieldIds =
                    particleSystem_->GetFieldIds();
                if (fieldIds.empty()) {
                    ImGui::TextDisabled("No fields");
                }
                for (ParticleSystem::FieldId fieldId : fieldIds) {
                    const ParticleFieldSettings* fieldData =
                        particleSystem_->GetFieldData(fieldId);
                    if (!fieldData) {
                        continue;
                    }

                    bool isEnabled = fieldData->isEnabled;
                    const std::string checkboxId =
                        "##HierarchyFieldEnabled" +
                        std::to_string(fieldId);
                    if (ImGui::Checkbox(checkboxId.c_str(), &isEnabled)) {
                        ParticleFieldSettings changedField = *fieldData;
                        changedField.isEnabled = isEnabled;
                        particleSystem_->ApplyFieldSettings(
                            fieldId,
                            changedField);
                        SelectField(fieldId);
                        statusMessage_ = "Field enabled state changed";
                        statusIsError_ = false;
                        wasInteracted = true;
                    }

                    ImGui::SameLine();
                    const std::string label =
                        "Field " + std::to_string(fieldId) +
                        "##HierarchyField" + std::to_string(fieldId);
                    const bool isSelected =
                        isFieldSelected_ && selectedFieldId_ == fieldId;
                    if (ImGui::Selectable(label.c_str(), isSelected)) {
                        SelectField(fieldId);
                        wasInteracted = true;
                    }
                }
                ImGui::TreePop();
            }
#endif
            return wasInteracted;
        }

        void DrawSceneOverlay(
            const DebugCamera& camera,
            float sceneX,
            float sceneY,
            float sceneWidth,
            float sceneHeight) const {
#ifdef USE_IMGUI
            if (!particleSystem_ || sceneWidth <= 0.0f ||
                sceneHeight <= 0.0f) {
                return;
            }

            const Matrix4x4 viewProjection = Multiply(
                camera.GetViewMatrix(),
                camera.GetProjectionMatrix());
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            drawList->PushClipRect(
                ImVec2(sceneX, sceneY),
                ImVec2(sceneX + sceneWidth, sceneY + sceneHeight),
                true);

            constexpr int edgeIndices[12][2] = {
                { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
                { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
                { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
            };

            const std::vector<ParticleSystem::FieldId> fieldIds =
                particleSystem_->GetFieldIds();
            for (ParticleSystem::FieldId fieldId : fieldIds) {
                const ParticleFieldSettings* field =
                    particleSystem_->GetFieldData(fieldId);
                if (!field) {
                    continue;
                }

                const Vector3 halfSize{
                    field->size.x * 0.5f,
                    field->size.y * 0.5f,
                    field->size.z * 0.5f
                };
                const Vector3 minimum{
                    field->position.x - halfSize.x,
                    field->position.y - halfSize.y,
                    field->position.z - halfSize.z
                };
                const Vector3 maximum{
                    field->position.x + halfSize.x,
                    field->position.y + halfSize.y,
                    field->position.z + halfSize.z
                };
                const Vector3 corners[8] = {
                    { minimum.x, minimum.y, minimum.z },
                    { maximum.x, minimum.y, minimum.z },
                    { maximum.x, maximum.y, minimum.z },
                    { minimum.x, maximum.y, minimum.z },
                    { minimum.x, minimum.y, maximum.z },
                    { maximum.x, minimum.y, maximum.z },
                    { maximum.x, maximum.y, maximum.z },
                    { minimum.x, maximum.y, maximum.z }
                };

                ImVec2 projectedCorners[8]{};
                bool isProjected[8]{};
                for (int cornerIndex = 0;
                    cornerIndex < 8;
                    ++cornerIndex) {
                    const Vector3& corner = corners[cornerIndex];
                    const float clipX =
                        corner.x * viewProjection.m[0][0] +
                        corner.y * viewProjection.m[1][0] +
                        corner.z * viewProjection.m[2][0] +
                        viewProjection.m[3][0];
                    const float clipY =
                        corner.x * viewProjection.m[0][1] +
                        corner.y * viewProjection.m[1][1] +
                        corner.z * viewProjection.m[2][1] +
                        viewProjection.m[3][1];
                    const float clipW =
                        corner.x * viewProjection.m[0][3] +
                        corner.y * viewProjection.m[1][3] +
                        corner.z * viewProjection.m[2][3] +
                        viewProjection.m[3][3];
                    if (clipW <= 0.0001f) {
                        continue;
                    }

                    const float normalizedX = clipX / clipW;
                    const float normalizedY = clipY / clipW;
                    projectedCorners[cornerIndex] = {
                        sceneX + (normalizedX + 1.0f) *
                            0.5f * sceneWidth,
                        sceneY + (1.0f - normalizedY) *
                            0.5f * sceneHeight
                    };
                    isProjected[cornerIndex] = true;
                }

                ImU32 color = IM_COL32(70, 190, 255, 230);
                float thickness = 1.5f;
                if (!field->isEnabled) {
                    color = IM_COL32(125, 125, 125, 190);
                }
                if (isFieldSelected_ && selectedFieldId_ == fieldId) {
                    color = IM_COL32(255, 210, 45, 255);
                    thickness = 3.0f;
                }

                for (const auto& edge : edgeIndices) {
                    if (!isProjected[edge[0]] ||
                        !isProjected[edge[1]]) {
                        continue;
                    }
                    drawList->AddLine(
                        projectedCorners[edge[0]],
                        projectedCorners[edge[1]],
                        color,
                        thickness);
                }

            }

            drawList->PopClipRect();
#else
            (void)camera;
            (void)sceneX;
            (void)sceneY;
            (void)sceneWidth;
            (void)sceneHeight;
#endif
        }

        void Draw() {
#ifdef USE_IMGUI
            ImGui::Text("Particle Effect");
            ImGui::Separator();

            ImGui::InputText(
                "JSON File",
                filePathBuffer_,
                sizeof(filePathBuffer_));

            if (ImGui::Button("Load JSON")) {
                Load();
            }
            ImGui::SameLine();
            if (ImGui::Button("Save JSON")) {
                Save();
            }
            ImGui::SameLine();
            if (ImGui::Button("Apply")) {
                Apply();
            }

            if (particleSystem_) {
                char selectedEmitterLabel[64]{};
                if (selectedEmitterId_ != 0) {
                    std::snprintf(
                        selectedEmitterLabel,
                        sizeof(selectedEmitterLabel),
                        "Emitter %llu",
                        static_cast<unsigned long long>(selectedEmitterId_));
                } else {
                    CopyText(
                        selectedEmitterLabel,
                        sizeof(selectedEmitterLabel),
                        "No emitter");
                }

                if (ImGui::BeginCombo(
                    "Emitter Instance",
                    selectedEmitterLabel)) {
                    const std::vector<ParticleSystem::EmitterId> emitterIds =
                        particleSystem_->GetEmitterIds();
                    for (ParticleSystem::EmitterId emitterId : emitterIds) {
                        char emitterLabel[64]{};
                        std::snprintf(
                            emitterLabel,
                            sizeof(emitterLabel),
                            "Emitter %llu",
                            static_cast<unsigned long long>(emitterId));
                        const bool isSelected =
                            emitterId == selectedEmitterId_;
                        if (ImGui::Selectable(emitterLabel, isSelected)) {
                            SelectEmitter(emitterId);
                        }
                        if (isSelected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }

                if (ImGui::Button("Add Emitter")) {
                    ParticleEffectData emitterData;
                    const ParticleSystem::EmitterId emitterId =
                        particleSystem_->CreateEmitter(emitterData);
                    if (emitterId == 0) {
                        SetError(particleSystem_->GetLastError());
                    } else {
                        SelectEmitter(emitterId);
                        statusMessage_ = "Emitter added";
                        statusIsError_ = false;
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Remove Emitter") &&
                    selectedEmitterId_ != 0) {
                    const ParticleSystem::EmitterId removedEmitterId =
                        selectedEmitterId_;
                    if (particleSystem_->RemoveEmitter(removedEmitterId)) {
                        selectedEmitterId_ = 0;
                        const std::vector<ParticleSystem::EmitterId> emitterIds =
                            particleSystem_->GetEmitterIds();
                        if (!emitterIds.empty()) {
                            SelectEmitter(emitterIds.front());
                        }
                        statusMessage_ = "Emitter removed";
                        statusIsError_ = false;
                    }
                }

                if (selectedEmitterId_ == 0) {
                    ImGui::Text("Create an emitter to edit its settings.");
                }

                ImGui::Separator();
                char selectedFieldLabel[64]{};
                if (selectedFieldId_ != 0) {
                    std::snprintf(
                        selectedFieldLabel,
                        sizeof(selectedFieldLabel),
                        "Field %llu",
                        static_cast<unsigned long long>(selectedFieldId_));
                } else {
                    CopyText(
                        selectedFieldLabel,
                        sizeof(selectedFieldLabel),
                        "No field");
                }

                if (ImGui::BeginCombo(
                    "Field Instance",
                    selectedFieldLabel)) {
                    const std::vector<ParticleSystem::FieldId> fieldIds =
                        particleSystem_->GetFieldIds();
                    for (ParticleSystem::FieldId fieldId : fieldIds) {
                        char fieldLabel[64]{};
                        std::snprintf(
                            fieldLabel,
                            sizeof(fieldLabel),
                            "Field %llu",
                            static_cast<unsigned long long>(fieldId));
                        const bool isSelected =
                            fieldId == selectedFieldId_;
                        if (ImGui::Selectable(fieldLabel, isSelected)) {
                            SelectField(fieldId);
                        }
                        if (isSelected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }

                if (ImGui::Button("Add Field")) {
                    ParticleFieldSettings fieldData;
                    const ParticleSystem::FieldId fieldId =
                        particleSystem_->CreateField(fieldData);
                    SelectField(fieldId);
                    statusMessage_ = "Field added";
                    statusIsError_ = false;
                }
                ImGui::SameLine();
                if (ImGui::Button("Remove Field") &&
                    selectedFieldId_ != 0) {
                    const ParticleSystem::FieldId removedFieldId =
                        selectedFieldId_;
                    if (particleSystem_->RemoveField(removedFieldId)) {
                        selectedFieldId_ = 0;
                        isFieldSelected_ = false;
                        const std::vector<ParticleSystem::FieldId> fieldIds =
                            particleSystem_->GetFieldIds();
                        if (!fieldIds.empty()) {
                            SelectField(fieldIds.front());
                        }
                        statusMessage_ = "Field removed";
                        statusIsError_ = false;
                    }
                }
            }

            if (particleSystem_ && selectedEmitterId_ != 0) {
                const char* playButtonLabel = "Pause";
                if (!particleSystem_->IsPlaying(selectedEmitterId_)) {
                    playButtonLabel = "Play";
                }
                if (ImGui::Button(playButtonLabel)) {
                    particleSystem_->SetPlaying(
                        selectedEmitterId_,
                        !particleSystem_->IsPlaying(selectedEmitterId_));
                }
                ImGui::SameLine();
                if (ImGui::Button("Restart")) {
                    particleSystem_->Restart(selectedEmitterId_);
                }
                ImGui::SameLine();
                ImGui::Text(
                    "Alive: %zu / %u",
                    particleSystem_->GetActiveParticleCount(
                        selectedEmitterId_),
                    editingData_.emitter.maxParticles);
            }

            if (statusIsError_) {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.35f, 0.3f, 1.0f),
                    "%s",
                    statusMessage_.c_str());
            } else {
                ImGui::TextColored(
                    ImVec4(0.38f, 0.78f, 0.52f, 1.0f),
                    "%s",
                    statusMessage_.c_str());
            }

            bool changed = false;
            bool fieldChanged = false;

            if (ImGui::CollapsingHeader(
                "Effect",
                ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::InputText(
                    "Name",
                    nameBuffer_,
                    sizeof(nameBuffer_))) {
                    editingData_.name = nameBuffer_;
                    changed = true;
                }
            }

            if (ImGui::CollapsingHeader(
                "Emitter",
                ImGuiTreeNodeFlags_DefaultOpen)) {
                changed |= ImGui::DragFloat3(
                    "Position",
                    &editingData_.emitter.position.x,
                    0.1f);
                changed |= ImGui::DragFloat3(
                    "Spawn Area",
                    &editingData_.emitter.spawnArea.x,
                    0.05f,
                    0.0f,
                    1000.0f);
                changed |= ImGui::DragFloat(
                    "Spawn Rate",
                    &editingData_.emitter.spawnRate,
                    1.0f,
                    0.0f,
                    10000.0f,
                    "%.1f / sec");
                changed |= ImGui::DragFloat(
                    "Emission Duration",
                    &editingData_.emitter.emissionDuration,
                    0.05f,
                    0.01f,
                    3600.0f,
                    "%.2f sec");

                int maximumParticles = static_cast<int>(
                    editingData_.emitter.maxParticles);
                if (ImGui::DragInt(
                    "Max Particles",
                    &maximumParticles,
                    1.0f,
                    1,
                    static_cast<int>(
                        ParticleEffectData::kMaximumParticleLimit))) {
                    editingData_.emitter.maxParticles =
                        static_cast<uint32_t>(maximumParticles);
                    changed = true;
                }
                changed |= ImGui::Checkbox(
                    "Loop",
                    &editingData_.emitter.loop);
            }

            if (ImGui::CollapsingHeader(
                "Particle",
                ImGuiTreeNodeFlags_DefaultOpen)) {
                changed |= ImGui::DragFloat(
                    "Life Time Min",
                    &editingData_.particle.lifeTime.min,
                    0.01f,
                    0.01f,
                    60.0f);
                changed |= ImGui::DragFloat(
                    "Life Time Max",
                    &editingData_.particle.lifeTime.max,
                    0.01f,
                    0.01f,
                    60.0f);
                changed |= ImGui::DragFloat3(
                    "Velocity Min",
                    &editingData_.particle.velocity.min.x,
                    0.05f);
                changed |= ImGui::DragFloat3(
                    "Velocity Max",
                    &editingData_.particle.velocity.max.x,
                    0.05f);
                changed |= ImGui::DragFloat3(
                    "Acceleration",
                    &editingData_.particle.acceleration.x,
                    0.05f);
                changed |= ImGui::ColorEdit4(
                    "Start Color",
                    &editingData_.particle.startColor.x);
                changed |= ImGui::ColorEdit4(
                    "End Color",
                    &editingData_.particle.endColor.x);
                changed |= ImGui::DragFloat(
                    "Start Size",
                    &editingData_.particle.startSize,
                    0.01f,
                    0.0f,
                    100.0f);
                changed |= ImGui::DragFloat(
                    "End Size",
                    &editingData_.particle.endSize,
                    0.01f,
                    0.0f,
                    100.0f);
            }

            if (ImGui::CollapsingHeader(
                "Render",
                ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::InputText(
                    "Texture",
                    texturePathBuffer_,
                    sizeof(texturePathBuffer_));
                if (ImGui::IsItemDeactivatedAfterEdit()) {
                    editingData_.render.texturePath = texturePathBuffer_;
                    changed = true;
                }

                const char* blendModes[] = { "Alpha", "Additive" };
                int selectedBlendMode = 1;
                if (editingData_.render.blendMode ==
                    ParticleBlendMode::Alpha) {
                    selectedBlendMode = 0;
                }
                if (ImGui::Combo(
                    "Blend Mode",
                    &selectedBlendMode,
                    blendModes,
                    2)) {
                    editingData_.render.blendMode =
                        ParticleBlendMode::Additive;
                    if (selectedBlendMode == 0) {
                        editingData_.render.blendMode =
                            ParticleBlendMode::Alpha;
                    }
                    changed = true;
                }
                changed |= ImGui::Checkbox(
                    "Billboard",
                    &editingData_.render.billboard);
            }

            if (selectedFieldId_ != 0 && ImGui::CollapsingHeader(
                "Force Field",
                ImGuiTreeNodeFlags_DefaultOpen)) {
                fieldChanged |= ImGui::DragFloat3(
                    "Field Position",
                    &editingFieldData_.position.x,
                    0.1f);
                fieldChanged |= ImGui::DragFloat3(
                    "Field Size",
                    &editingFieldData_.size.x,
                    0.05f,
                    0.0f,
                    1000.0f);
                fieldChanged |= ImGui::DragFloat3(
                    "Field Acceleration",
                    &editingFieldData_.acceleration.x,
                    0.05f);
                fieldChanged |= ImGui::Checkbox(
                    "Field Enabled",
                    &editingFieldData_.isEnabled);
            }

            if (changed) {
                Apply();
            }
            if (fieldChanged) {
                ApplyField();
            }
#endif
        }

        const ParticleEffectData& GetEditingData() const {
            return editingData_;
        }

        const std::string& GetFilePath() const {
            return filePath_;
        }

        bool SaveCurrentData() {
            return ParticleEffectSerializer::Save(
                filePath_, editingData_, GetFieldSettings());
        }

    private:
        void Apply() {
            editingData_.render.texturePath = texturePathBuffer_;
            ValidateParticleEffectData(editingData_);

            if (!particleSystem_) {
                SetError("ParticleSystem is not available");
                return;
            }
            if (selectedEmitterId_ == 0) {
                SetError("Particle emitter is not selected");
                return;
            }
            if (!particleSystem_->ApplySettings(
                selectedEmitterId_,
                editingData_)) {
                SetError(particleSystem_->GetLastError());
                return;
            }
            if (selectedFieldId_ != 0 &&
                !particleSystem_->ApplyFieldSettings(
                    selectedFieldId_,
                    editingFieldData_)) {
                SetError("Particle field is not available");
                return;
            }
            statusMessage_ = "Applied to runtime";
            statusIsError_ = false;
        }

        void ApplyField() {
            ValidateParticleFieldSettings(editingFieldData_);
            if (!particleSystem_ || selectedFieldId_ == 0) {
                SetError("Particle field is not selected");
                return;
            }
            if (!particleSystem_->ApplyFieldSettings(
                selectedFieldId_,
                editingFieldData_)) {
                SetError("Particle field is not available");
                return;
            }
            statusMessage_ = "Field applied to runtime";
            statusIsError_ = false;
        }

        void Load() {
            filePath_ = filePathBuffer_;
            ParticleEffectData loaded;
            std::vector<ParticleFieldSettings> loadedFields;
            if (!ParticleEffectSerializer::Load(
                filePath_, loaded, loadedFields)) {
                SetError("Failed to load JSON: " + filePath_);
                return;
            }

            editingData_ = loaded;
            CopyText(nameBuffer_, sizeof(nameBuffer_), editingData_.name);
            CopyText(
                texturePathBuffer_,
                sizeof(texturePathBuffer_),
                editingData_.render.texturePath);
            Apply();
            if (!statusIsError_) {
                particleSystem_->ClearFields();
                selectedFieldId_ = 0;
                isFieldSelected_ = false;
                for (const ParticleFieldSettings& field : loadedFields) {
                    const ParticleSystem::FieldId fieldId =
                        particleSystem_->CreateField(field);
                    if (selectedFieldId_ == 0) {
                        SelectField(fieldId);
                    }
                }
                particleSystem_->Restart(selectedEmitterId_);
                statusMessage_ = "Loaded: " + filePath_;
            }
        }

        void Save() {
            filePath_ = filePathBuffer_;
            editingData_.name = nameBuffer_;
            editingData_.render.texturePath = texturePathBuffer_;
            ValidateParticleEffectData(editingData_);
            if (!ParticleEffectSerializer::Save(
                filePath_, editingData_, GetFieldSettings())) {
                SetError("Failed to save JSON: " + filePath_);
                return;
            }
            statusMessage_ = "Saved: " + filePath_;
            statusIsError_ = false;
        }

        void SetError(const std::string& message) {
            statusMessage_ = message;
            statusIsError_ = true;
        }

        void SelectEmitter(ParticleSystem::EmitterId emitterId) {
            if (!particleSystem_) {
                return;
            }
            const ParticleEffectData* emitterData =
                particleSystem_->GetEmitterData(emitterId);
            if (!emitterData) {
                return;
            }
            selectedEmitterId_ = emitterId;
            isFieldSelected_ = false;
            editingData_ = *emitterData;
            CopyText(nameBuffer_, sizeof(nameBuffer_), editingData_.name);
            CopyText(
                texturePathBuffer_,
                sizeof(texturePathBuffer_),
                editingData_.render.texturePath);
        }

        void SelectField(ParticleSystem::FieldId fieldId) {
            if (!particleSystem_) {
                return;
            }
            const ParticleFieldSettings* fieldData =
                particleSystem_->GetFieldData(fieldId);
            if (!fieldData) {
                return;
            }
            selectedFieldId_ = fieldId;
            isFieldSelected_ = true;
            editingFieldData_ = *fieldData;
        }

        std::vector<ParticleFieldSettings> GetFieldSettings() const {
            std::vector<ParticleFieldSettings> fields;
            if (!particleSystem_) {
                return fields;
            }
            const std::vector<ParticleSystem::FieldId> fieldIds =
                particleSystem_->GetFieldIds();
            fields.reserve(fieldIds.size());
            for (ParticleSystem::FieldId fieldId : fieldIds) {
                const ParticleFieldSettings* field =
                    particleSystem_->GetFieldData(fieldId);
                if (field) {
                    fields.push_back(*field);
                }
            }
            return fields;
        }

        static void CopyText(
            char* destination,
            size_t destinationSize,
            const std::string& source) {
            std::snprintf(
                destination,
                destinationSize,
                "%s",
                source.c_str());
        }

        ParticleSystem* particleSystem_ = nullptr;
        ParticleSystem::EmitterId selectedEmitterId_ = 0;
        ParticleSystem::FieldId selectedFieldId_ = 0;
        bool isFieldSelected_ = false;
        ParticleEffectData editingData_;
        ParticleFieldSettings editingFieldData_;
        std::string filePath_;
        std::string statusMessage_;
        bool statusIsError_ = false;
        char filePathBuffer_[512]{};
        char nameBuffer_[128]{};
        char texturePathBuffer_[512]{};
    };

}
