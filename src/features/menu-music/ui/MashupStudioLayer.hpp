#pragma once

// Full-screen mashup studio: layered clips, timeline editing, per-clip tools
// (trim/offset/volume/pan/fades/speed/pitch/EQ/echo/reverb/filters), preview
// playback and export (GD music folder with a custom song ID, or any folder).

#include <Geode/Geode.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../mashup/MashupModel.hpp"
#include "../mashup/MashupRenderer.hpp"

class PaimonDrawNode;

namespace geode {
class TextInput;
class ScrollLayer;
class Scrollbar;
}
namespace FMOD { class Sound; class Channel; }

namespace paimon::menumusic {

class MashupStudioLayer : public cocos2d::CCLayer {
public:
    using cocos2d::CCLayer::init;
    static MashupStudioLayer* create();
    static void open();

protected:
    enum class InspectorTab : int { Time = 0, Mix = 1, Fx = 2, Master = 3 };
    enum class ParamId : int {
        Offset, Start, Length, Speed,
        Volume, Pan, FadeIn, FadeOut,
        Pitch, Bass, Treble, Echo, Reverb, LowPass, HighPass,
        MasterVol, Normalize
    };
    enum class DragMode : int {
        None, Move, TrimStart, TrimEnd, Scrub, TimelineVScroll, TimelineHScroll
    };
    enum class PreviewState : int { Idle, Rendering, Playing };

    struct LibraryRow {
        std::string trackId;
        std::string path;
        std::string title;
        std::string artist;
        int durationMs = 0;
        bool downloaded = false;
    };
    struct ParamBinding {
        ParamId param = ParamId::Offset;
        cocos2d::CCLabelBMFont* label = nullptr;
        CCMenuItemSpriteExtra* toggleBtn = nullptr;
    };

    bool init() override;
    void onExit() override;
    void cleanup() override;
    void update(float dt) override;
    void registerWithTouchDispatcher() override;
    bool scrollWheel(float vertical, float horizontal) override;
    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void keyBackClicked() override;

    void computeLayout();
    void buildBackground();
    void buildTopBar();
    void buildTimelinePanel();
    void buildSourcePanel();
    void buildInspectorPanel();

    void setStatus(std::string const& text, cocos2d::ccColor3B color);

    // sources
    void rebuildLibraryRows();
    void rebuildSourceList();
    void onSearchChanged(std::string const& query);
    void onClearSearch();
    std::string makeClipId();
    void addClipFromPath(std::string const& path, std::string const& title, int durationMs);
    void probeClipDuration(std::string const& clipId, std::string const& path);
    void importAudioFile();
    void addCurrentTrack();

    // timeline
    double currentProjectDurationMs() const;
    double timelineViewStartMs() const;
    double timelineViewSpanMs() const;
    float timelineTrackLeft() const;
    float timelineTrackRight() const;
    float timelinePxPerMs() const;
    float rowCenterY(int slot) const;
    int timelineRowSlotsVisible() const;
    bool timelineBlockBounds(MashupClip const& clip, int slot, float& x0, float& x1) const;
    void ensureRowVisible(int index);
    void setTimelineZoom(float zoom);
    void scrollTimelineRows(int delta);
    void refreshTimelineHeader();
    void redrawTimeline();
    void redrawPlayhead();
    void seekPlayheadFromCanvasX(float canvasX);
    void scrollTimelineFromVScrollbarY(float canvasY);
    void scrollTimelineFromHScrollbarX(float canvasX);
    void selectClip(int index);
    MashupClip* selectedClip();
    MashupClip const* selectedClip() const;

    // inspector
    void setInspectorTab(int tab);
    void rebuildInspectorParams();
    void refreshInspectorValues();
    void scheduleInspectorRebuild();
    void adjustParam(ParamId param, int direction);
    void toggleBoolParam(ParamId param);
    std::string formatParamValue(ParamId param) const;
    static char const* paramTitle(ParamId param);

    // actions
    void onClipMute();
    void onClipSolo();
    void onClipDuplicate();
    void onClipDelete();
    void onClipMoveUp();
    void onClipMoveDown();
    void onClear();
    void onPreview();
    void onExport();
    void ensureFfmpeg(std::function<void()> onReady);

    // draft persistence
    std::filesystem::path draftPath() const;
    std::string serializeDraftJson() const;
    void loadDraft();
    void markDraftDirty();
    void saveDraftNow();
    void writeDraftInline();

    // preview
    void startPreviewRender();
    void stopPreview(bool natural);
    void stopPreviewIfNeeded();
    void refreshPreviewButton();
    void cleanupPreviewFiles();

    MashupProject m_project;
    int m_selectedClip = -1;
    int m_timelineRowOffset = 0;
    std::uint64_t m_clipCounter = 0;
    std::string m_search;
    std::vector<LibraryRow> m_libraryRows;
    bool m_closing = false;

    // responsive layout rects
    cocos2d::CCSize m_winSize{480.f, 320.f};
    cocos2d::CCRect m_topRect;
    cocos2d::CCRect m_timelinePanelRect;
    cocos2d::CCRect m_timelineCanvasRect;
    cocos2d::CCRect m_sourcePanelRect;
    cocos2d::CCRect m_sourceListRect;
    cocos2d::CCRect m_inspectorPanelRect;
    float m_statusMaxW = 140.f;
    float m_inspectorClipMaxW = 80.f;

    // timeline zoom & scroll
    float m_timelineZoom = 1.0f;
    double m_timelineScrollMs = 0.0;
    float m_timelineScrollAccum = 0.f;

    InspectorTab m_inspectorTab = InspectorTab::Time;
    bool m_inspectorRebuildQueued = false;

    DragMode m_dragMode = DragMode::None;
    int m_dragClip = -1;
    float m_dragTouchStartX = 0.f;
    float m_dragPxPerMs = 1.f;
    double m_dragFreezeTotalMs = 0.0;
    int m_dragInitOffsetMs = 0;
    int m_dragInitTrimStartMs = 0;
    int m_dragInitLengthMs = 0;

    PreviewState m_previewState = PreviewState::Idle;
    std::uint64_t m_previewGeneration = 0;
    std::shared_ptr<MashupRenderHandle> m_previewHandle;
    std::string m_previewFilePath;
    FMOD::Sound* m_previewSound = nullptr;
    FMOD::Channel* m_previewChannel = nullptr;
    int m_playheadMs = 0;

    bool m_draftDirty = false;
    float m_draftSaveTimer = 0.f;

    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    CCMenuItemSpriteExtra* m_previewBtn = nullptr;
    CCMenuItemSpriteExtra* m_exportBtn = nullptr;

    cocos2d::CCNode* m_timelineRoot = nullptr;
    PaimonDrawNode* m_timelineDraw = nullptr;
    cocos2d::CCNode* m_timelineLabels = nullptr;
    PaimonDrawNode* m_playheadDraw = nullptr;
    cocos2d::CCNode* m_timelineEmptyNode = nullptr;
    cocos2d::CCLabelBMFont* m_timelineSummaryLabel = nullptr;
    cocos2d::CCLabelBMFont* m_timelineZoomLabel = nullptr;
    CCMenuItemSpriteExtra* m_timelineUpBtn = nullptr;
    CCMenuItemSpriteExtra* m_timelineDownBtn = nullptr;
    CCMenuItemSpriteExtra* m_timelineZoomOutBtn = nullptr;
    CCMenuItemSpriteExtra* m_timelineZoomInBtn = nullptr;
    CCMenuItemSpriteExtra* m_timelineZoomFitBtn = nullptr;

    cocos2d::CCNode* m_sourcePanel = nullptr;
    geode::ScrollLayer* m_sourceScroll = nullptr;
    geode::Scrollbar* m_sourceScrollbar = nullptr;
    cocos2d::CCLabelBMFont* m_sourceEmptyLabel = nullptr;
    cocos2d::CCLabelBMFont* m_sourceCountLabel = nullptr;
    CCMenuItemSpriteExtra* m_searchClearBtn = nullptr;
    geode::TextInput* m_searchInput = nullptr;
    float m_sourceScrollTargetY = 0.f;
    bool m_sourceScrollTargetSet = false;

    cocos2d::CCNode* m_inspectorRoot = nullptr;
    cocos2d::CCNode* m_inspectorParamsRoot = nullptr;
    cocos2d::CCMenu* m_inspectorParamsMenu = nullptr;
    cocos2d::CCMenu* m_inspectorTabsMenu = nullptr;
    cocos2d::CCMenu* m_inspectorActionsMenu = nullptr;
    cocos2d::CCLabelBMFont* m_inspectorHint = nullptr;
    cocos2d::CCLabelBMFont* m_inspectorClipLabel = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_tabItems;
    std::vector<ParamBinding> m_paramBindings;
    CCMenuItemSpriteExtra* m_actionMute = nullptr;
    CCMenuItemSpriteExtra* m_actionSolo = nullptr;
    CCMenuItemSpriteExtra* m_actionDuplicate = nullptr;
    CCMenuItemSpriteExtra* m_actionDelete = nullptr;
    CCMenuItemSpriteExtra* m_actionUp = nullptr;
    CCMenuItemSpriteExtra* m_actionDown = nullptr;
};

} // namespace paimon::menumusic
