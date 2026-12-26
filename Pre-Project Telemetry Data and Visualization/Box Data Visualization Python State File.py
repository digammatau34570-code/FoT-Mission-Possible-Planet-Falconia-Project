# state file generated using paraview version 6.2.0-RC2
import paraview
paraview.compatibility.major = 6
paraview.compatibility.minor = 2

#### import the simple module from the paraview
from paraview.simple import *
#### disable automatic camera reset on 'Show'
paraview.simple._DisableFirstRenderCameraReset()

# ----------------------------------------------------------------
# setup views used in the visualization
# ----------------------------------------------------------------

# Create a new 'Render View'
renderView1 = CreateView('RenderView')
renderView1.Set(
    ViewSize=[508, 755],
    CenterOfRotation=[5.5, 8.5, 5.235],
    CameraPosition=[32.68901297389467, -1.4081690169006, 48.903284011264745],
    CameraFocalPoint=[9.546075748408406, 9.510993257518145, 12.905862193656255],
    CameraViewUp=[-0.8369328933553474, -0.3269984219670924, 0.43887966921569527],
)

# Create a new 'SpreadSheet View'
spreadSheetView1 = CreateView('SpreadSheetView')
spreadSheetView1.Set(
    ColumnToSort='',
    BlockSize=1024,
)

SetActiveView(None)

# ----------------------------------------------------------------
# setup view layouts
# ----------------------------------------------------------------

# create new layout object 'SpreadsheetData'
spreadsheetData = CreateLayout(name='SpreadsheetData')
spreadsheetData.AssignView(0, spreadSheetView1)
spreadsheetData.SetSize(400, 400)

# create new layout object 'Surface Render'
surfaceRender = CreateLayout(name='Surface Render')
surfaceRender.AssignView(0, renderView1)
surfaceRender.SetSize(508, 755)

# ----------------------------------------------------------------
# restore active view
SetActiveView(renderView1)
# ----------------------------------------------------------------

# ----------------------------------------------------------------
# setup the data processing pipelines
# ----------------------------------------------------------------

# create a new 'CSV Reader'
boxDataFinalforParaviewcsv = CSVReader(registrationName='Box Data Final for Paraview.csv', FileName=['C:\\Users\\Shawn\\Downloads\\Box Data Final for Paraview - Sheet1.csv'])

# create a new 'Table To Points'
tableToPoints1 = TableToPoints(registrationName='TableToPoints1', Input=boxDataFinalforParaviewcsv)
tableToPoints1.Set(
    XColumn='X',
    YColumn='Y',
    ZColumn='Z (cm)',
    KeepAllDataArrays=1,
)

# create a new 'Delaunay 2D'
delaunay2D1 = Delaunay2D(registrationName='Delaunay2D1', Input=tableToPoints1)

# create a new 'Loop Subdivision'
loopSubdivision1 = LoopSubdivision(registrationName='LoopSubdivision1', Input=delaunay2D1)
loopSubdivision1.NumberofSubdivisions = 3

# ----------------------------------------------------------------
# setup the visualization in view 'renderView1'
# ----------------------------------------------------------------

# show data from loopSubdivision1
loopSubdivision1Display = Show(loopSubdivision1, renderView1, 'GeometryRepresentation')

# get color transfer function/color map for 'Zcm'
zcmLUT = GetColorTransferFunction('Zcm')
zcmLUT.Set(
    RGBPoints=GenerateRGBPoints(
        range_min=-0.1625,
        range_max=10.6325,
    ),
    ScalarRangeInitialized=1.0,
)

# trace defaults for the display properties.
loopSubdivision1Display.Set(
    Representation='Surface',
    ColorArrayName=['POINTS', 'Z (cm)'],
    LookupTable=zcmLUT,
)

# init the 'Piecewise Function' selected for 'ScaleTransferFunction'
loopSubdivision1Display.ScaleTransferFunction.Points = [0.0, 0.0, 0.5, 0.0, 11.0, 1.0, 0.5, 0.0]

# init the 'Piecewise Function' selected for 'OpacityTransferFunction'
loopSubdivision1Display.OpacityTransferFunction.Points = [0.0, 0.0, 0.5, 0.0, 11.0, 1.0, 0.5, 0.0]

# setup the color legend parameters for each legend in this view

# get color legend/bar for zcmLUT in view renderView1
zcmLUTColorBar = GetScalarBar(zcmLUT, renderView1)
zcmLUTColorBar.Set(
    Title='Z (cm)',
    ComponentTitle='',
)

# set color bar visibility
zcmLUTColorBar.Visibility = 1

# show color legend
loopSubdivision1Display.SetScalarBarVisibility(renderView1, True)

# ----------------------------------------------------------------
# setup the visualization in view 'spreadSheetView1'
# ----------------------------------------------------------------

# show data from tableToPoints1
tableToPoints1Display = Show(tableToPoints1, spreadSheetView1, 'SpreadSheetRepresentation')

# trace defaults for the display properties.
tableToPoints1Display.Assembly = ''

# ----------------------------------------------------------------
# setup color maps and opacity maps used in the visualization
# note: the Get..() functions create a new object, if needed
# ----------------------------------------------------------------

# get opacity transfer function/opacity map for 'Zcm'
zcmPWF = GetOpacityTransferFunction('Zcm')
zcmPWF.Set(
    Points=[-0.1625, 0.0, 0.5, 0.0, 10.6325, 1.0, 0.5, 0.0],
    ScalarRangeInitialized=1,
)

# ----------------------------------------------------------------
# setup animation scene, tracks and keyframes
# note: the Get..() functions create a new object, if needed
# ----------------------------------------------------------------

# get time animation track
timeAnimationCue1 = GetTimeTrack()

# initialize the animation scene

# get the time-keeper
timeKeeper1 = GetTimeKeeper()

# initialize the timekeeper

# initialize the animation track

# get animation scene
animationScene1 = GetAnimationScene()

# initialize the animation scene
animationScene1.Set(
    ViewModules=[spreadSheetView1, renderView1],
    Cues=timeAnimationCue1,
    AnimationTime=0.0,
)

# ----------------------------------------------------------------
# restore active source
SetActiveSource(loopSubdivision1)
# ----------------------------------------------------------------

# ----------------------------------------------------------------
# setup camera links
# ----------------------------------------------------------------


##--------------------------------------------
## You may need to add some code at the end of this python script depending on your usage, eg:
#
## Render all views to see them appears
# RenderAllViews()
#
## Interact with the view, usefull when running from pvpython
# Interact()
#
## Save a screenshot of the active view
# SaveScreenshot("path/to/screenshot.png")
#
## Save a screenshot of a layout (multiple splitted view)
# SaveScreenshot("path/to/screenshot.png", GetLayout())
#
## Save all "Extractors" from the pipeline browser
# SaveExtracts()
#
## Save a animation of the current active view
# SaveAnimation()
#
## Please refer to the documentation of paraview.simple
## https://www.paraview.org/paraview-docs/nightly/python/
##--------------------------------------------