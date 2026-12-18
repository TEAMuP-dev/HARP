/**
 * @file MediaDisplayComponent.h
 * @brief Parent class for shared functionality of media displays.
 * @author TEAMuP
 */

#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>

#include "../gui/MultiButton.h"
#include "../gui/Palette.h"
#include "OutputLabelComponent.h"

#include "../utils/Labels.h"
#include "../utils/Logging.h"

using namespace juce;

class MediaDisplayComponent;

enum class DisplayMode
{
    Input,
    Output,
    Hybrid, // All functionality
    Thumbnail, // Reduced functionality
    Preview // Media area only (for preview pane)
};

/* One audio output shared by every track. A device opened for each track would leave a device
   and an audio thread running for every track of every tab and of the media clipboard, and
   some systems allow only one client per device. The manager mixes all of its callbacks. */
struct SharedAudioDevice
{
    SharedAudioDevice() { manager.initialise(0, 2, nullptr, true, {}, nullptr); }

    AudioDeviceManager manager;
};

class OptionalBannerComponent : public Component
{
public:
    void paint(Graphics& g) override;
};

class TimeAxisStrip : public Component
{
public:
    explicit TimeAxisStrip(MediaDisplayComponent* ownerIn) : owner(ownerIn) {}

    void paint(Graphics& g) override;

private:
    MediaDisplayComponent* owner = nullptr;
};

class ColorablePanel : public Component
{
public:
    ColorablePanel(Colour color = Colours::darkgrey) : defaultColor(color), backgroundColor(color)
    {
    }

    void paint(Graphics& g) override { g.fillAll(backgroundColor); }

    void setColor() { setColor(defaultColor); }

    void setColor(Colour newColor)
    {
        backgroundColor = newColor;
        repaint();
    }

private:
    Colour defaultColor;
    Colour backgroundColor;
};

class MediaDisplayComponent : public Component,
                              public ChangeListener,
                              public ChangeBroadcaster,
                              public DragAndDropTarget,
                              public FileDragAndDropTarget,
                              private Timer,
                              private ScrollBar::Listener
{
public:
    MediaDisplayComponent();
    MediaDisplayComponent(String name,
                          bool req = true,
                          bool fromDAW = false,
                          DisplayMode mode = DisplayMode::Hybrid);
    ~MediaDisplayComponent() override;

    static StringArray getSupportedExtensions();
    virtual StringArray getInstanceExtensions() = 0;

    void paint(Graphics& g) override;
    void paintOverChildren(Graphics& g) override;
    virtual void resized() override;

    // A thumbnail track can be reached with the Tab key and selected without a mouse
    bool keyPressed(const KeyPress& key) override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType cause) override;
    std::unique_ptr<AccessibilityHandler> createAccessibilityHandler() override;
    void repositionLabels();

    // Returns a fixed height in pixels this display should occupy, or 0 to use flex sizing.
    virtual int getFixedHeight() const { return 0; }

    void setTrackID(Uuid id) { trackID = id; }
    Uuid getTrackID() { return trackID; }

    void setTrackName(String name);
    String getTrackName() { return trackName; }

    bool isRequired() const { return required; }
    bool isLinkedToDAW() const { return linkedToDAW; }

    bool isInputTrack() const { return (displayMode == DisplayMode::Input) || isHybridTrack(); }
    bool isOutputTrack() const { return (displayMode == DisplayMode::Output) || isHybridTrack(); }
    bool isHybridTrack() const { return displayMode == DisplayMode::Hybrid; }
    bool isThumbnailTrack() const { return displayMode == DisplayMode::Thumbnail; }
    bool isPreviewTrack() const { return displayMode == DisplayMode::Preview; }

    void setMediaInstructions(String instructions) { mediaInstructions = instructions; }

    /* Whether a file can be loaded into this track, by its folder button or by a drop. A
       track is closed to both while its model is processing, so that it keeps showing what
       was sent. */
    void setFileLoadingEnabled(bool enabled);

    void resetDisplay(); // Reset all state and media
    void initializeDisplay(const URL& filePath); // Initialize new display
    void updateDisplay(const URL& filePath); // Add new file to existing display

    virtual void loadMediaFile(const URL& filePath) = 0;

    URL getOriginalFilePath() { return originalFilePath; }

    bool isFileLoaded() const { return ! originalFilePath.isEmpty(); }

    /** Whether a wheel event over this track is used to zoom or scrub its media. */
    virtual bool usesMouseWheel() const { return isFileLoaded() && ! isThumbnailTrack(); }

    bool isInterestedInFileDrag(const StringArray& /*files*/) override { return acceptsFiles(); }

    bool isInterestedInDragSource(const DragAndDropTarget::SourceDetails& details) override
    {
        return acceptsFiles() && details.description.isString();
    }

    void itemDropped(const DragAndDropTarget::SourceDetails& details) override
    {
        String filePath = details.description.toString();
        if (filePath.isNotEmpty())
        {
            filesDropped(StringArray(filePath), 0, 0);
        }
    }

    bool isDuplicateFile(const URL& filePath);

    void saveFileCallback();
    void copyFileCallback();

    virtual double getTotalLengthInSecs() = 0;
    virtual double getTimeAtOrigin() { return visibleRange.getStart(); }
    virtual float getPixelsPerSecond();
    const Range<double>& getVisibleRange() const { return visibleRange; }

    virtual void setPlaybackPosition(double t) { transportSource.setPosition(t); }
    virtual double getPlaybackPosition() { return transportSource.getCurrentPosition(); }

    void selectTrack();
    void deselectTrack();
    bool isCurrentlySelected() { return isSelected; }

    void start();
    void stop();
    void pause();

    virtual bool isPlaying() { return transportSource.isPlaying(); }
    virtual bool isPaused() const { return paused; }

    // Called whenever playback starts, pauses, or stops
    std::function<void()> onPlaybackStateChanged;
    // Called when the media of a thumbnail is double-clicked
    std::function<void()> onMediaDoubleClick;

    int getNumOverheadLabels();

    void addOverheadLabel(OverheadLabelComponent* l);
    void removeOverheadLabel(OverheadLabelComponent* l);

    void addLabelOverlay(LabelOverlayComponent* l);
    void removeLabelOverlay(LabelOverlayComponent* l);

    void addLabels(const LabelList& labels);
    void clearLabels();

protected:
    void resetTransport();

    virtual void updateVisibleRange(Range<double> r);

    virtual void mouseWheelMove(const MouseEvent&, const MouseWheelDetails& wheel) override;

    static constexpr int controlSpacing = 1;
    static constexpr int scrollBarSize = 8;
    static constexpr int timeAxisHeight = 20;
    static constexpr int labelHeight = 20;

    /* A track stacks fixed chrome above and below its media: a strip for overhead
       labels, the time axis, and the horizontal scrollbar. A track shorter than
       these plus a usable content area cannot show the media at all, and leaves
       the content area with a negative height to paint into. */
    static constexpr int overheadPanelHeight = labelHeight + 2 * controlSpacing;
    static constexpr int horizontalScrollBarHeight = scrollBarSize + 2 * controlSpacing;
    static constexpr int minimumContentHeight = 40;

public:
    /** Height consumed by the strips a track always stacks around its media. */
    static constexpr int fixedChromeHeight =
        overheadPanelHeight + timeAxisHeight + horizontalScrollBarHeight;

    /** Shortest a track can be and still show anything of its media. */
    static constexpr int minimumUsefulHeight = fixedChromeHeight + minimumContentHeight;

    /** Shortest this track can be and still show its media and every button in its header. */
    int getMinimumHeight() const;

protected:
    // Media (audio or MIDI) content area
    Component contentComponent;

    String mediaInstructions;

    Range<double> visibleRange;

    std::unique_ptr<TimeAxisStrip> timeAxisStrip;

    AudioFormatManager formatManager;
    SharedResourcePointer<SharedAudioDevice> audioDevice;

    AudioSourcePlayer sourcePlayer;
    AudioTransportSource transportSource;

private:
    void initializeButtons();

    void timerCallback() override;
    virtual void visibleRangeCallback() { repaint(); }
    virtual void changeListenerCallback(ChangeBroadcaster*) override { repaint(); }

    virtual void resetMedia() = 0;
    void resetPaths();
    void resetScrollBar();
    void resetButtonState();
    void updatePlaybackButtons();

    // Only a header beside the media, as on input and output tracks, has buttons
    bool hasHeaderButtons() const { return ! isThumbnailTrack() && ! isPreviewTrack(); }

    bool acceptsFiles() const { return isInputTrack() && fileLoadingEnabled; }
    int getNumHeaderButtons() const;

    // Header buttons are stacked in a column, each with a margin above and below
    static constexpr int headerButtonSize = 25;
    static constexpr int headerButtonMargin = 2;
    static constexpr int headerMargin = 4;

    void setOriginalFilePath(URL filePath);

    virtual void postLoadActions(const URL& filePath) = 0;

    void filesDropped(const StringArray& files, int /*x*/, int /*y*/) override;

    void chooseFileCallback();

    virtual Component* getMediaComponent() { return this; }

    /** Whether this track has a timeline for a playback cursor to move along. */
    virtual bool hasPlaybackCursor() const { return ! isThumbnailTrack(); }

    virtual float getMediaHeight() { return static_cast<float>(getMediaComponent()->getHeight()); }
    virtual float getMediaWidth() { return static_cast<float>(getMediaComponent()->getWidth()); }
    virtual float getVerticalControlsWidth() { return 0.0f; }

    virtual float getMediaXPos() { return 0.0f; }
    double mediaXToTime(const float mX);
    float timeToMediaX(const double t);
    float mediaXToDisplayX(const float mX);
    virtual float mediaYToDisplayY(const float mY) { return mY; }
    int correctMediaXBounds(float mX, float width);

    void horizontalMove(double deltaT);
    void horizontalZoom(double deltaZoom, double scrollPosT);

    void scrollBarMoved(ScrollBar* scrollBarThatHasMoved, double scrollBarRangeStart) override;

    void unlinkFromDAW();

    virtual void startPlaying() { transportSource.start(); }
    virtual void stopPlaying() { transportSource.stop(); }

    void updateCursorPosition();

    void mouseEnter(const MouseEvent& /*e*/) override;
    void mouseExit(const MouseEvent& /*e*/) override;

    void mouseDown(const MouseEvent& e) override;
    void mouseDrag(const MouseEvent& e) override;
    void mouseUp(const MouseEvent& e) override;
    void mouseDoubleClick(const MouseEvent& e) override;

    // Moves the playback position to the mouse, where the track allows it
    void seekToMouse(const MouseEvent& e);
    // Drags the track's file to another track, the media clipboard, or another application
    void startFileDrag(const MouseEvent& e);

    virtual bool shouldRenderLabel(const std::unique_ptr<OutputLabel>& /*l*/) const { return true; }

    const int textSpacing = 2;
    const int minFontSize = 10;

    Colour defaultColor = Colours::darkgrey;
    Colour graphicsColor = Colours::lightblue;
    Colour cursorColor = Colours::white.withAlpha(0.85f);
    // The accent used for whatever is selected or highlighted on the Home tab and model tabs
    Colour selectionColor = ModelStyle::accentDark;
    Colour linkedToDAWColor = Colours::purple.withAlpha(0.5f);
    Colour overheadPanelColor = Colours::darkgrey.darker();

    // Panel with labels / buttons
    ColorablePanel headerComponent { defaultColor };
    // Buttons area subcomponent
    Component buttonsComponent;
    // Media + overhead panel (if any)
    Component mediaAreaContainer;

    // Header sub-components
    Label trackNameLabel;
    MultiButton playPauseButton;
    MultiButton::Mode playButtonActiveInfo;
    MultiButton::Mode playButtonInactiveInfo;
    MultiButton::Mode pauseButtonInfo;
    MultiButton stopButton;
    MultiButton::Mode stopButtonActiveInfo;
    MultiButton::Mode stopButtonInactiveInfo;
    MultiButton chooseFileButton;
    MultiButton::Mode chooseFileButtonActiveInfo;
    MultiButton::Mode chooseFileButtonInactiveInfo;
    MultiButton saveFileButton;
    MultiButton::Mode saveFileButtonActiveInfo;
    MultiButton::Mode saveFileButtonInactiveInfo;
    MultiButton copyFileButton;
    MultiButton::Mode copyFileButtonActiveInfo;
    MultiButton::Mode copyFileButtonInactiveInfo;

    // Banner shown on left edge of optional input tracks
    OptionalBannerComponent optionalBanner;

    // Panel displaying overhead labels
    ColorablePanel overheadPanel { overheadPanelColor };

    // Flex for whole display
    FlexBox mainFlexBox;
    // Flex for header area (label and buttons)
    FlexBox headerFlexBox;
    // Flex for header buttons
    FlexBox buttonsFlexBox;
    // Flex for media / overhead panel (if any)
    FlexBox mediaAreaFlexBox;

    Uuid trackID;
    String trackName;
    const bool required = true;
    bool linkedToDAW = false;
    const DisplayMode displayMode;

    bool isSelected = false;

    // Only for focus that arrived by keyboard, not by a click
    bool showFocusRing = false;
    bool paused = false;
    bool fileLoadingEnabled = true;

    URL originalFilePath;

    std::unique_ptr<FileChooser> chooseFileBrowser;
    std::unique_ptr<FileChooser> saveFileBrowser;

    double horizontalZoomFactor;
    ScrollBar horizontalScrollBar { false };

    const float cursorWidth = 1.5f;
    DrawableRectangle currentPositionCursor;

    OwnedArray<LabelOverlayComponent> labelOverlays;
    OwnedArray<OverheadLabelComponent> overheadLabels;

    bool isLabelRepositioningScheduled = false;

    SharedResourcePointer<InstructionsMessage> instructionsMessage;
    SharedResourcePointer<StatusMessage> statusMessage;
};
