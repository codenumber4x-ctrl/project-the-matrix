# ParaView features

Produced from ParaView 6.2.1 (VTK 9.7.2) itself. Do not edit by hand. All of them are
reachable from the Results page, because the platform is built on ParaView.

## Sources and file readers

242 entries.

| Name in Python | Label | What it does | Settings |
|---|---|---|---|
| `AMRGaussianPulseSource` | AMR GaussianPulse Source | Create AMR dataset w/ Gaussian Pulse | 10 |
| `AMReXGridReader` | AMReX/BoxLib Grid Reader | Reads AMReX plotfiles (grids) data. | 9 |
| `AMReXParticlesReader` | AMReX/BoxLib Particles Reader | Reader for AMReX particle data | 6 |
| `AVSucdSeriesReader` | AVS UCD Reader | Read a dataset in AVS UCD format. | 7 |
| `ArrowSource` | Arrow | Create a 3D arrow | 6 |
| `AvmeshReader` | Avmesh Reader | Read an AVMESH file | 2 |
| `Axes` | Axes | Create three lines representing X, Y and Z axes | 3 |
| `BDFReader` | BDF Reader | Read the Nastran BDF format. | 1 |
| `BlockSelectionSource` | Block Selection Source |  | 7 |
| `BlockSelectorsSelectionSource` | Block Selectors Selection Source |  | 8 |
| `CGNSSeriesReader` | CGNS Series Reader | Read a dataset in CGNS format. | 26 |
| `CMLMoleculeReader` | CML Molecule Reader | A reader for Chemical Markup Language (CML) | 1 |
| `CONVERGECFDCGNSReader` | CONVERGECFD CGNS Reader | Reads CONVERGECFD CGNS post files. | 8 |
| `CONVERGECFDReader` | CONVERGECFD Reader | Reads a CONVERGE CFD post file. | 6 |
| `CSVReader` | CSV Reader | Read a Delimited Text values file. | 12 |
| `CellGridSource` | Cell Grid Source | Create a cell grid with one type of cell. | 1 |
| `CityGML Reader` | CityGML Reader | Reads CityGML data files. | 6 |
| `CompositeCellGridReader` | Composite CellGrid Reader | Reader for discontinuous Galerkin and other cell-grid data | 5 |
| `CompositeDataIDSelectionSource` | Composite Data ID Selection Source |  | 7 |
| `ConeSource` | Cone | 3D cone of a given radius and height | 6 |
| `CubeSource` | Box | 3D box with specified X, Y, and Z lengths | 4 |
| `CylinderSource` | Cylinder | 3D cylinder of a given radius and height | 5 |
| `DEMReader` | DEM Reader | Read a dataset in DEM format | 1 |
| `DICOMReader` | DICOM Reader (directory) | Reads DICOM files. | 1 |
| `DICOMReaderSingle` | DICOM Reader (Single File) | Reads DICOM file | 1 |
| `DataObjectGenerator` | Data Object Generator | Produces simple (composite or atomic) data sets for testing. | 1 |
| `DiskSource` | Disk | Create a 3D disk | 4 |
| `DistributedTrivialProducer` | Distributed Trivial Producer |  | 2 |
| `ERFReader` | ERF HDF5 data reader | Reads ERF HDF5 data files. | 10 |
| `EllipseSource` | Ellipse | Create an elliptical arc | 8 |
| `EnsembleDataReader` | Ensemble Data Reader | Reads ensemble CSV files | 4 |
| `EnzoParticlesReader` | ENZO AMR Particles Reader | Reads AMR particles from an ENZO dataset | 10 |
| `EnzoReader` | Enzo Reader | Read hierarchical box dataset from an Enzo file. | 10 |
| `ExodusIIReader` | Exodus II Reader | Read Exodus II files. | 65 |
| `ExodusRestartReader` | Restarted Sim Exodus Reader | Read Exodus files from simulation restarts. | 64 |
| `FDSReader` | FDS Reader | Reads .smv files outputed from the FDS code. | 4 |
| `FLUENTCFFReader` | Fluent CFF Case Reader | Reads a dataset in Fluent CFF file format. | 8 |
| `FLUENTReader` | Fluent Case Reader | Reads a dataset in Fluent file format. | 5 |
| `FacetReader` | Facet Reader | Read a dataset in Facet format. | 1 |
| `FastUniformGrid` | Fast Uniform Grid | Create a 3D uniform grid with scalar and vector arrays. | 5 |
| `FlashParticlesReader` | FLASH AMR Particles Reader | Reads AMR particles from FLASH dataset | 9 |
| `FlashReader` | Flash Reader | Read hierarchical box dataset from a Flash dataset. | 9 |
| `FrustumSelectionSource` | Frustum Selection Source |  | 7 |
| `GlobalIDSelectionSource` | Global ID Selection Source |  | 7 |
| `GlyphSource2D` | 2D Glyph | Create a 2D glyph | 6 |
| `H5PartReader` | H5 Part Reader |  | 12 |
| `H5RageReader` | HDF5 Rage Reader | Read Rage HDF files. | 4 |
| `HDFReader` | VTKHDF Reader | Read VTKHDF data files. | 12 |
| `HDRReader` | HDR Reader | Reads a file in Radiance HDR format. | 1 |
| `HierarchicalDataIDSelectionSource` | Hierarchical Data ID Selection Source |  | 7 |
| `HierarchicalFractal` | Hierarchical Fractal | Hierarchical fractal | 9 |
| `HyperTreeGridReader` | HyperTreeGrid Reader | Reads HyperTreeGrid data | 5 |
| `HyperTreeGridSource` | Hyper Tree Grid | Create a hyper tree grid | 7 |
| `IDSelectionSource` | ID Selection Source |  | 7 |
| `IOSSCellGridReader` | IOSS Cell-Grid Reader | Read IOSS-supported data as cell-grids. | 55 |
| `IOSSReader` | IOSS Reader | Reader for IOSS-supported data | 70 |
| `ImageMandelbrotSource` | Mandelbrot | Create a Mandelbrot representation | 6 |
| `ImageReader` | Image Reader | Read a series of raw files. | 13 |
| `JPEGSeriesReader` | JPEG Series Reader | Read a series of JPEG files. | 4 |
| `LANLX3DReader` | LANLX3DReader | Read a LANL X3D file. | 2 |
| `LSDynaReader` | LS Dyna Reader | Read LS-Dyna databases (d3plot). | 22 |
| `LegacyVTKFileReader` | Legacy VTK Reader | Read legacy VTK files. | 3 |
| `LineSource` | Line | Create a line between two points | 5 |
| `LiveProgrammableSource` | Live Programmable Source |  | 8 |
| `LocationSelectionSource` | Location Selection Source |  | 7 |
| `LogoSource` | Logo |  | 1 |
| `MFIXReader` | MFIX Reader | Reads a dataset in MFIX file format. | 4 |
| `MPASReader` | NetCDF MPAS reader | Read unstructured grid MPAS data from a file. | 19 |
| `MRCSeriesReader` | MRC Series Reader | Read a series of MRC files. | 2 |
| `MetaImageReader` | Meta File Series Reader | Read a series of meta images. | 3 |
| `MultiServerProxy` | Remote Source Proxy | This proxy allow the user to automatically embed inside a built-in session data objects that belong to other servers | 1 |
| `Nek5000Reader` | Nek5000 Reader | Read Nek5000 data files. | 6 |
| `NetCDFCAMReader` | NetCDF CAM reader | Read unstructured grid NetCDF files in CAM format. | 11 |
| `NetCDFPOPReader` | NetCDF POP reader | Read rectilinear grid data from a NetCDF file in the POP format. | 6 |
| `NetCDFUGRIDReader` | NetCDF UGRID reader | Read unstructured grid NetCDF files in UGRID format. | 8 |
| `NetworkImageSource` | Network Image Source |  | 3 |
| `NrrdReader` | Nrrd Reader | Read raw image files with Nrrd meta data. | 2 |
| `OMETIFFReader` | OME TIFF Reader | Reads an OME-TIFF file. | 6 |
| `OMFReader` | OMFReader | Read OMF files. | 4 |
| `OpenFOAMReader` | Open FOAM Reader | Read OpenFOAM data files. | 26 |
| `OutlineSource` | Outline Source | Create an outline from the bounds | 1 |
| `P3DReader` | PLOT3D Reader | Read PLOT3D files. | 16 |
| `PLYReader` | PLY Reader | Read PLY polygonal files. | 5 |
| `PNGSeriesReader` | PNG Series Reader | Read a PNG file. | 7 |
| `PTSReader` | PTS Reader | Read a pointset in PTS format | 5 |
| `PVDReader` | PVD Reader | Read a PVD file. | 8 |
| `PVTrivialProducer` | PV Trivial Producer |  | 1 |
| `PVTrivialProducer2` | PV Trivial Producer2 |  | 0 |
| `ParticleReader` | Particles Reader | Read particle data. | 7 |
| `PartitionedDataSetCollectionSource` | PartitionedDataSetCollection Source | Create vtkPartitionedDataSetCollection | 1 |
| `PedigreeIDSelectionSource` | Pedigree ID Selection Source |  | 8 |
| `PhastaReader` | Phasta Reader | Read datasets stored in the Phasta format. | 2 |
| `PlaneSource` | Plane | Create a parallelogram from an origin and two points | 5 |
| `Plot3DMetaReader` | PLOT3D Meta-File Reader | The main goal of this reader is to make it easy to read PLOT3D files or time series of PLOT3D files. | 2 |
| `PointSource` | Point Source | Create a point cloud | 3 |
| `PolyLineSource` | Poly Line Source | Create a poly line from one or more points. | 2 |
| `PolyPointSource` | Poly Point Source | Create polydata from one or more points. | 1 |
| `ProStarReader` | proSTAR (STARCD) Reader | Reads geometry in proSTAR (STARCD) file format. | 2 |
| `ProgrammableSource` | Programmable Source | Executes a python script to produce data. | 6 |
| `Protractor` | Protractor | Create a protractor | 1 |
| `RTAnalyticSource` | Wavelet | Create a rectilinear grid containing a wavelet | 11 |
| `RTXMLPolyDataReader` | RTXML Poly Data Reader |  | 6 |
| `RandomHyperTreeGridSource` | Hyper Tree Grid (Random) | Create a random hyper tree grid | 6 |
| `Ruler` | Ruler | Create a ruler | 2 |
| `SAVGReader` | SAVG Reader |  | 1 |
| `SEPReader` | SEP Reader | Stanford Exploration Project files reader. | 13 |
| `SLACParticleReader` | SLAC Particle Data Reader | The SLAC Particle data reader. | 2 |
| `SLACReader` | SLAC Data Reader | A reader for a data format used by Omega3p, Tau3p, and several other tools used at the Standford Linear Accelerator Center (SLAC) | 11 |
| `SPCTHRestartReader` | Restarted Sim Spy Plot Reader | Read SPCTH files from simulation restarts. | 12 |
| `SegY Reader` | SegY Reader | Reads SEG-Y data files. | 7 |
| `SelectionQuerySource` | Selection Query Source |  | 14 |
| `SelectionSourceBase` | Selection Source Base |  | 6 |
| `SpatioTemporalHarmonicsSource` | Spatio Temporal Harmonics Uniform Grid | Create a 3D uniform grid with a spatio-temporal harmonics array. | 4 |
| `SphereSource` | Sphere | Create a 3D sphere | 8 |
| `SplineSource` | Spline Source | Tessellate parametric functions. | 2 |
| `SuperquadricSource` | Superquadric | Create a superquadric according to the theta and phi roundness parameters | 9 |
| `TIFFReader` | TIFF Reader | Read a TIFF file. | 1 |
| `TIFFSeriesReader` | TIFF Series Reader | Read a series of TIFF files. | 6 |
| `TecplotReader` | Tecplot Reader | Read files in the Tecplot ASCII file format. | 5 |
| `TecplotTableReaderCore` | Tecplot Table Reader |  | 6 |
| `TemporalCache` | Temporal Cache Source | Caches data per time step. | 4 |
| `Test3DWidget` | Test3D Widget |  | 1 |
| `TextSource` | Text | Display text | 1 |
| `ThresholdSelectionSource` | Threshold Selection Source |  | 8 |
| `TimeSource` | Time Source | Produces a sine wave over time | 5 |
| `TimeToTextConvertorSource` | Annotate Time | Show animation time as text | 1 |
| `TrivialProducer` | Trivial Producer |  | 0 |
| `TruchasReader` | TRUCHAS Reader | Reads TRUCHAS data | 8 |
| `UnstructuredCellTypes` | Unstructured Cell Types | Generate cells of the specified type | 6 |
| `UnstructuredPOPReader` | Unstructured NetCDF POP reader | Read rectlinear grid data from a NetCDF file in the POP format and converts it into unstructured data. | 6 |
| `VASPAnimationReader` | VASP Animation Reader | Read a VASP animation file. | 2 |
| `VASPTessellationReader` | VASP Tessellation Reader | Read a VASP tessellation file. | 2 |
| `VPICReader` | VPIC Reader | Read VPIC simulation files. | 11 |
| `ValueSelectionSource` | Value Selection Source |  | 8 |
| `VectorText` | 3D Text | Create a 3D text object | 1 |
| `VelodyneAMRReader` | Velodyne AMR Reader | Read Velodyne AMR. | 9 |
| `VisItANSYSReader` | VisIt ANSYS Reader |  | 11 |
| `VisItAUXFileReader` | VisIt AUXFile Reader |  | 11 |
| `VisItBOVReader` | VisIt BOV Reader |  | 11 |
| `VisItCEAucdReader` | VisIt CEA ucd Reader |  | 11 |
| `VisItCMATReader` | VisIt CMAT Reader |  | 11 |
| `VisItCTRLReader` | VisIt CTRL Reader |  | 11 |
| `VisItChomboReader` | VisIt Chombo Reader |  | 11 |
| `VisItClawReader` | VisIt Claw Reader |  | 11 |
| `VisItCurve2DReader` | VisIt Curve2D Reader |  | 11 |
| `VisItDDCMDReader` | VisIt DDCMD Reader |  | 11 |
| `VisItDyna3DReader` | VisIt Dyna3D Reader |  | 11 |
| `VisItExtrudedVolReader` | VisIt Extruded Vol Reader |  | 11 |
| `VisItFLASHReader` | VisIt FLASH Reader |  | 11 |
| `VisItFluentReader` | VisIt Fluent Reader |  | 11 |
| `VisItGGCMReader` | VisIt GGCM Reader |  | 11 |
| `VisItGTCReader` | VisIt GTC Reader |  | 11 |
| `VisItGULPReader` | VisIt GULP Reader |  | 11 |
| `VisItGadgetReader` | VisIt Gadget Reader |  | 11 |
| `VisItH5NimrodReader` | VisIt H5Nimrod Reader |  | 11 |
| `VisItImageReader` | VisIt Image Reader |  | 11 |
| `VisItLAMMPSDumpReader` | VisIt LAMMPS Dump Reader |  | 11 |
| `VisItLAMMPSStructureReader` | VisIt LAMMPS Structure Reader |  | 11 |
| `VisItLinesReader` | VisIt Lines Reader |  | 11 |
| `VisItM3DC1Reader` | VisIt M3DC1 Reader |  | 11 |
| `VisItM3DReader` | VisIt M3D Reader |  | 11 |
| `VisItMFIXCDFReader` | VisIt MFIXCDF Reader |  | 11 |
| `VisItMFIXReader` | VisIt MFIX Reader |  | 11 |
| `VisItMM5Reader` | VisIt MM5 Reader |  | 11 |
| `VisItMirandaReader` | VisIt Miranda Reader |  | 11 |
| `VisItNASTRANReader` | VisIt NASTRAN Reader |  | 11 |
| `VisItNek5000Reader` | VisIt Nek5000 Reader |  | 11 |
| `VisItNetCDFADAPTReader` | VisIt NetCDF ADAPT Reader |  | 11 |
| `VisItNetCDFCCSM_MTSDReader` | VisIt NetCDF CCSM_MTSD Reader |  | 11 |
| `VisItNetCDFCCSM_STSDReader` | VisIt NetCDF CCSM_STSD Reader |  | 11 |
| `VisItNetCDFFVCOMParticleReader` | VisIt NetCDF FVCOM Particle Reader |  | 11 |
| `VisItNetCDFFVCOM_MTMDReader` | VisIt NetCDF FVCOM_MTMD Reader |  | 11 |
| `VisItNetCDFFVCOM_MTSDReader` | VisIt NetCDF FVCOM_MTSD Reader |  | 11 |
| `VisItNetCDFFVCOM_STSDReader` | VisIt NetCDF FVCOM_STSD Reader |  | 11 |
| `VisItNetCDFLODIParticleReader` | VisIt NetCDF LODI Particle Reader |  | 11 |
| `VisItNetCDFLODIReader` | VisIt NetCDF LODI Reader |  | 11 |
| `VisItOVERFLOWReader` | VisIt OVERFLOW Reader |  | 11 |
| `VisItOpenFOAMReader` | VisIt OpenFOAM Reader |  | 11 |
| `VisItPATRANReader` | VisIt PATRAN Reader |  | 11 |
| `VisItPFLOTRANReader` | VisIt PFLOTRAN Reader |  | 11 |
| `VisItPLOT2DReader` | VisIt PLOT2D Reader |  | 11 |
| `VisItPLOT3DReader` | VisIt PLOT3D Reader |  | 11 |
| `VisItParaDisReader` | VisIt ParaDis Reader |  | 11 |
| `VisItParaDisTecplotReader` | VisIt ParaDiS Tecplot Reader |  | 11 |
| `VisItPixieReader` | VisIt Pixie Reader |  | 11 |
| `VisItPoint3DReader` | VisIt Point3D Reader |  | 11 |
| `VisItProteinDataBankReader` | VisIt Protein Data Bank Reader |  | 11 |
| `VisItRAWReader` | VisIt RAW Reader |  | 11 |
| `VisItSAMRAIReader` | VisIt SAMRAI Reader |  | 11 |
| `VisItSARReader` | VisIt SAR Reader |  | 11 |
| `VisItSASReader` | VisIt SAS Reader |  | 11 |
| `VisItSpheralReader` | VisIt Spheral Reader |  | 11 |
| `VisItTFTReader` | VisIt TFT Reader |  | 11 |
| `VisItTSurfReader` | VisIt TSurf Reader |  | 11 |
| `VisItTecplotBinaryReader` | VisIt Tecplot Binary Reader |  | 11 |
| `VisItTecplotReader` | VisIt Tecplot Reader |  | 11 |
| `VisItTetradReader` | VisIt Tetrad Reader |  | 11 |
| `VisItUNICReader` | VisIt UNIC Reader |  | 11 |
| `VisItVASPCHGCARReader` | VisIt VASP CHGCAR Reader |  | 11 |
| `VisItVASPOUTCARReader` | VisIt VASP OUTCAR Reader |  | 11 |
| `VisItVASPPOSCARReader` | VisIt VASP POSCAR Reader |  | 11 |
| `VisItVelodyneReader` | VisIt Velodyne Reader |  | 11 |
| `VisItVsReader` | VisIt Vs Reader |  | 11 |
| `VisItXYZReader` | VisIt XYZ Reader |  | 11 |
| `VisItXmdvReader` | VisIt Xmdv Reader |  | 11 |
| `WindBladeReader` | WindBlade reader | Read WindBlade simulation files. | 4 |
| `XMLHierarchicalBoxDataReader` | XML Hierarchical Box Data reader | Read a VTK data file containing a hierarchical box dataset. | 5 |
| `XMLImageDataReader` | XML Image Data Reader | Read VTK XML image data files. | 9 |
| `XMLMultiBlockDataReader` | XML MultiBlock Data Reader | Read VTK XML multiblock datasets. | 12 |
| `XMLPHyperTreeGridReader` | XML Partitioned HyperTree Grid Reader | Read partitioned VTK XML htg data files. | 3 |
| `XMLPImageDataReader` | XML Partitioned Image Data Reader | Read partitioned VTK XML image data files. | 9 |
| `XMLPPolyDataReader` | XML Partitioned Polydata Reader | Read partitioned VTK XML polydata files. | 9 |
| `XMLPRectilinearGridReader` | XML Partitioned Rectilinear Grid Reader | Read partitioned VTK XML rectilinear grid data files. | 9 |
| `XMLPStructuredGridReader` | XML Partitioned Structured Grid Reader | Read partitioned VTK XML structured grid data files. | 9 |
| `XMLPTableReader` | XML Partitioned Table Reader | Read partitioned VTK XML table data files. | 7 |
| `XMLPUnstructuredGridReader` | XML Partitioned Unstructured Grid Reader | Read partitioned VTK XML unstructured grid data files. | 9 |
| `XMLPartitionedDataSetCollectionReader` | XML Partitioned Dataset Collection Reader | Read VTK XML partitioned datasets. | 12 |
| `XMLPartitionedDataSetReader` | XML Partitioned Dataset Reader | Read VTK XML partitioned datasets. | 10 |
| `XMLPolyDataReader` | XML PolyData Reader | Read VTK XML polydata files. | 9 |
| `XMLRectilinearGridReader` | XML Rectilinear Grid Reader | Read VTK XML rectilinear grid data files. | 9 |
| `XMLStructuredGridReader` | XML Structured Grid Reader | Read VTK XML structured grid data files. | 9 |
| `XMLTableReader` | XML Table Reader | Read VTK XML table files. | 7 |
| `XMLUniformGridAMRReader` | XML UniformGrid AMR Reader | Read a VTK data file containing AMR dataset. | 10 |
| `XMLUnstructuredGridReader` | XML Unstructured Grid Reader | Read VTK XML unstructured grid data files. | 9 |
| `Xdmf3ReaderS` | Xdmf3 Reader S | Reads XDMF data files so that they can be visualized using VTK. | 9 |
| `Xdmf3ReaderT` | Xdmf3 Reader T | Reads XDMF data files so that they can be visualized using VTK. | 9 |
| `XdmfReader` | XDMF Reader | Read XDMF data files. | 12 |
| `byureader` | BYU Reader | Read Movie.BYU files. | 1 |
| `ensight` | EnSight Reader | Read EnSight files. | 7 |
| `ensightMS` | EnSight Master Server Reader | Read parallel EnSight files. | 8 |
| `gaussiancubereader` | Gaussian Cube Reader | Read Gaussian Cube data files. | 1 |
| `glTF 2.0 Reader` | glTF Reader | Read a glTF file | 8 |
| `netCDFReader` | NetCDF Reader | Read regular arrays from NetCDF files. | 11 |
| `objreader` | Wavefront OBJ Reader | Read Wavefront .OBJ files. | 1 |
| `offreader` | Object File Format OFF Reader | Read .OFF files. | 1 |
| `pdbreader` | PDB Reader | Read PDB files. | 1 |
| `pvtkfile` | Partitioned Legacy VTK Reader | Read partitioned legacy VTK files. | 1 |
| `spcthhistoryreader` | spcth history reader | Read a comma-separated spctch history file. | 4 |
| `spcthreader` | Spy Plot Reader | Read files in the Spy Plot format. | 13 |
| `stlreader` | STL Reader | Read STL files. | 4 |
| `vrmlreader` | VRML Reader | Read VRML 2.0 files. | 1 |
| `xyzreader` | XYZ Reader | Read XYZ molecular data files. | 2 |

## Filters

277 entries.

| Name in Python | Label | What it does | Settings |
|---|---|---|---|
| `AMRConnectivity` | AMR Connectivity | Fragment Identification | 5 |
| `AMRDualClip` | AMR Dual Clip | Clip with decimation. | 6 |
| `AMRDualContour` | AMR Contour | Iso surface cell array. | 9 |
| `AMRFragmentIntegration` | AMR Fragment Integration | Fragment Integration | 5 |
| `AMRFragmentsFilter` | AMR Fragments Filter | Meta Fragment filter | 9 |
| `AMRResampleFilter` | Resample AMR | Converts AMR data to a uniform grid | 7 |
| `AMRToMultiBlock` | Convert AMR dataset to Multi-block | Convert AMR to Multiblock | 1 |
| `AdaptiveResampleToImage` | Adaptive Resample To Image |  | 3 |
| `AggregateDataSet` | Aggregate Dataset | Aggregate a dataset onto a subset of processes. | 3 |
| `AlignImageOrigin` | Align Image Origins | Make image origins consistent. | 2 |
| `AngularPeriodicFilter` | Angular Periodic Filter | Periodic Filter. | 10 |
| `AnimateModes` | Animate Modes | Animate mode shapes | 8 |
| `AnnotateAttributeData` | Annotate Attribute Data | Adds a text annotation to a Render View | 5 |
| `AnnotateGlobalData` | Annotate Global Data | Filter for annotating with global/field data | 5 |
| `AnnotateSelection` | Annotate Selection | Filter for annotating selection | 4 |
| `Append` | Append Datasets | Append multiple datasets into one. | 3 |
| `AppendAttributes` | Append Attributes | Puts all input arrays into the single output. | 1 |
| `AppendMolecule` | Append Molecule | Append molecules into a single molecule. | 1 |
| `AppendPolyData` | Append Geometry | Append multiple parts into one. | 2 |
| `AppendReductionFilter` | Append Reduce |  | 8 |
| `AppendSelections` | Append Selections | Append multiple selections into one selection. | 6 |
| `ArbitrarySourceStreamTracer` | Stream Tracer With Custom Source | Integrate streamlines in a vector field. | 17 |
| `AttributeDataToTableFilter` | Extract Attributes | Extract attribute data as a table. | 3 |
| `AxisAlignedReflect` | Axis-Aligned Reflect | Reflect input over an axis aligned plane. | 5 |
| `AxisAlignedSlice` | Axis-Aligned Slice | Slice input data with an Axis-Aligned cut function. | 5 |
| `AxisAlignedTransform` | Axis-Aligned Transform | Apply an axis-aligned affine transformation. | 5 |
| `BlockIds` | Block Ids | Generate point scalars from level. | 1 |
| `BoundaryMeshQuality` | Boundary Mesh Quality | Evaluate metrics on the boundary faces of a volumetric mesh. | 4 |
| `BrownianPoints` | Random Vectors | Create a new random vector array. | 3 |
| `CTHPart` | Extract CTH Parts | Extract a part from a CTH dataset. | 8 |
| `Calculator` | Calculator | Compute new attribute arrays. | 11 |
| `CellCenters` | Cell Centers | Convert cells to vertices. | 2 |
| `CellDataToPointData` | Cell Data to Point Data | Convert cell data to point data. | 5 |
| `CellDerivatives` | Compute Derivatives | Computes derivatives of scalars/vectors. | 5 |
| `CellGridCenters` | CellGrid Centers | Create a vertex at each cell center. | 1 |
| `CellGridPointProbe` | CellGrid Probe | Sample input polydata points with a cell grid. | 3 |
| `CellGridToUnstructuredGrid` | Cell Grid To Unstructured Grid | Convert a cell grid to an unstructured grid. | 1 |
| `CellGridTransform` | Cell Grid Transform | Apply a geometric transform to a cell grid. | 2 |
| `CellGridWarp` | Cell Grid Warp | Deform a cell-grid's shape by a vector-valued cell-attribute. | 3 |
| `CellQuality` | Cell Quality | Evaluate geometric cell quality. | 4 |
| `CellSize` | Cell Size | Compute cell sizes. | 10 |
| `CleanPolyData` | Clean | Merge coincident points. | 9 |
| `CleanUnstructuredGrid` | Clean to Grid | Merge points. | 6 |
| `CleanUnstructuredGridCells` | Clean Cells to Grid | Merge cells. | 1 |
| `ClientServerMoveData` | Client Server Move Data |  | 3 |
| `Clip` | Clip | Clip with an implicit function. | 11 |
| `ClipClosedSurface` | Clip Closed Surface | Clip a polygonal dataset with a plane to produce closed surfaces | 9 |
| `ColorByArray` | Color By Array | This filter generate a color based image data based on a selected data scalar | 5 |
| `ComputeCellGridElevation` | CellGrid Elevation | Add a new attribute representing elevation. | 6 |
| `ComputeCellGridSides` | Compute Sides | Compute external-facing sides of conforming cells. | 4 |
| `ComputeMoleculeBonds` | Compute Molecule Bonds | Compute the bonds of a molecule. | 3 |
| `ComputeQuartiles` | Compute Quartiles | Compute the quartiles table from a dataset or table. | 1 |
| `ConnectedSurfaceProperties` | Connected Surface Properties | Compute volume, area, and centroid of multiple polygonal objects | 3 |
| `ContingencyStatistics` | Contingency Statistics | Compute a statistical model of a dataset and/or assess the dataset with a statistical model. | 6 |
| `Contour` | Contour | Generate isolines or isosurfaces. | 12 |
| `ConvertPolyhedra` | Convert Polyhedral Cells |  | 1 |
| `ConvertSelection` | Convert Selection |  | 6 |
| `ConvertToCellGrid` | Convert To Cell Grid | Convert unstructured grids into cell grids. | 1 |
| `ConvertToMultiBlock` | Convert To MultiBlock |  | 1 |
| `ConvertToPartitionedDataSetCollection` | Convert To PartitionedDataSetCollection |  | 1 |
| `ConvertToPointCloud` | Convert To Point Cloud | Convert any dataset to a point cloud. | 2 |
| `Coordinates` | Coordinates | Optionally add point and cell centers as point and cell data arrays. | 3 |
| `CountCellFaces` | Count Cell Faces | Adds a new cell data array containing the number of faces per cell. | 2 |
| `CountCellVertices` | Count Cell Vertices | Adds a new cell data array containing the number of vertices per cell. | 2 |
| `CriticalTime` | Critical Time | Compute critical time values | 7 |
| `Curvatures` | Curvature | Compute the curvature at each point. | 3 |
| `Cut` | Slice | Slice datasets with surfaces. | 9 |
| `D3` | D3 | Repartition a data set. | 4 |
| `DataSetRegionSurfaceFilter` | Extract Region Surface | Extract 2D boundary surface. | 9 |
| `DataSetSurfaceFilter` | Extract Surface | Extract 2D boundary surface. | 5 |
| `DataSetTriangleFilter` | Tetrahedralize | Convert to tetrahedrons and triangles. | 1 |
| `DateToNumeric` | Date To Numeric | Convert dates to numeric values. | 2 |
| `DecimatePolyline` | Decimate Polyline | Reduce the number of lines in a polyline. | 4 |
| `DecimatePro` | Decimate | Reduce the number of triangles in a model. | 5 |
| `DeflectNormals` | Deflect Normals | Deflects the normals with a given vector field. | 5 |
| `Delaunay2D` | Delaunay 2D | Create 2D Delaunay triangulation of input points. | 6 |
| `Delaunay3D` | Delaunay 3D | Create a 3D Delaunay triangulation of input points. | 9 |
| `DescriptiveStatistics` | Descriptive Statistics | Compute a statistical model of a dataset and/or assess the dataset with a statistical model. | 8 |
| `ElevationFilter` | Elevation | Create a point array representing elevation. | 4 |
| `EnvironmentAnnotation` | Environment Annotation | Adds annotation overlay. | 7 |
| `EqualizerFilter` | Equalizer Filter |  | 6 |
| `EvenlySpacedStreamlines2D` | Evenly Spaced Streamlines 2D | Produce evenly spaced streamlines in a 2D vector field. | 13 |
| `ExplodeDataSet` | Explode Data Set | Explode DataSet into a Composite structure, based on data value. | 5 |
| `ExtractBlock` | Extract Block | Extract block | 3 |
| `ExtractCellsAlongLine` | Extract Cells Along Line | Extract cells along input line. | 3 |
| `ExtractCellsAlongLineCustom` | Extract Cells Along Lines Custom Source | Extract cells along input lines from custom source | 2 |
| `ExtractCellsByType` | Extract Cells By Type | Extract cells based on their type. | 3 |
| `ExtractComponent` | Extract Component | Extract Component. | 4 |
| `ExtractEdges` | Extract Edges | Covert data to wireframe. | 1 |
| `ExtractEnclosedPoints` | Extract Enclosed Points | Extract points inside a closed points surface | 6 |
| `ExtractFieldDataOverTime` | Plot Global Variables Over Time | Extracts and plots data in field data over time. | 2 |
| `ExtractGeometry` | Extract Cells By Region | Extract cells that are inside/outside a region or at a region boundary. | 6 |
| `ExtractGhostCells` | Extract Ghost Cells | Extract ghost cells so they can be visualized. | 2 |
| `ExtractGrid` | Extract Subset | Extract a subgrid or subsample. | 6 |
| `ExtractHierarchicalDataSets` | Extract AMR Blocks | Extract datasets. | 2 |
| `ExtractHistogram` | Histogram | Extract a histogram from field data. | 9 |
| `ExtractHistogram2D` | Histogram 2D | Extract a 2D histogram from field data. | 14 |
| `ExtractLocation` | Extract Location | Sample or extracy cells at a point. | 3 |
| `ExtractParticlesOverTime` | Extract Particles Over Time | Extract particles that pass through a volume over time. | 3 |
| `ExtractSelection` | Extract Selection | Extract different type of selections. | 4 |
| `ExtractSelectionOverTime` | Plot Selection Over Time | Extracts selection over time and then plots it. | 3 |
| `ExtractStatisticalModelTables` | Extract Statistical Model Tables | Extract statistical model tables. | 1 |
| `ExtractSubsetWithSeed` | Extract Subset With Seed |  | 3 |
| `ExtractTimeSteps` | Extract Time Steps | Extract time steps from data. | 7 |
| `FFTSelectionOverTime` | FFT Of Selection Over Time | Extracts selection over time and plots the FFT | 2 |
| `FeatureEdges` | Feature Edges | Extract edges that meet the feature criteria. | 8 |
| `FeatureEdgesRegionIds` | Feature Edges Region Ids | Generate Region Ids | 3 |
| `FieldArraysFromFile` | Field Arrays From File | Adds arrays to a data object. | 3 |
| `FieldDataToDataSetAttribute` | Field Data to Attribute | Pass field data arrays to the requested attribute. | 4 |
| `FiniteElementFieldDistributor` | Finite Element Field Distributor | Distribute finite element fields. | 1 |
| `ForceStaticMesh` | Force Static Mesh | Force output to be a static mesh | 2 |
| `ForceTime` | Force Time |  | 3 |
| `GaussianSplatter` | Gaussian Resampling | Point to voxel splatter. | 14 |
| `GenerateStatistics` | Generate Statistics | Compute a statistical model of a dataset. | 3 |
| `GenerateTimeSteps` | Generate Time Steps | Generate time steps on any input data. | 3 |
| `GenericClip` | Clip Generic Dataset | Clip with an implicit plane, sphere or with scalars. | 6 |
| `GenericContour` | Contour Generic Dataset | Generate isolines or isosurfaces. | 7 |
| `GenericCut` | Slice Generic Dataset | Cut datasets with planes or spheres. | 4 |
| `GenericGeometryFilter` | Extract Generic Dataset Surface | Extract geometry from a higher-order dataset | 2 |
| `GenericOutlineFilter` | Outline Generic DataSet | Generates a bounding box. | 1 |
| `GenericStreamTracer` | Stream Tracer For Generic Datasets | Integrate streamlines in a vector field. | 13 |
| `GenericTessellator` | Tessellate Generic Dataset | Tessellate a higher-order dataset | 1 |
| `GeometryFilter` | Geometry Filter |  | 5 |
| `GhostCells` | Ghost Cells | Generate ghosts. | 7 |
| `GlobalPointAndCellIds` | Global Point And Cell Ids | Generate global point and cell ids. | 2 |
| `Glyph` | Glyph | Generate glyphs that represent attributes in the input data set. | 12 |
| `GlyphWithCustomSource` | Glyph With Custom Source | Generate glyphs that represent attributes in the input data set. | 12 |
| `Gradient` | Gradient | Compute the gradient for any type of dataset. | 17 |
| `GradientMagnitude` | Gradient Magnitude | Compute the gradient magnitude. | 2 |
| `GroupDataSets` | Group Datasets | Group multiple inputs into one collection. | 4 |
| `GroupTimeSteps` | Group Time Steps | Group all the time steps in the input into one collection with no time. | 1 |
| `HyperTreeGridDepthLimiter` | HyperTreeGrid Depth Limiter | Limit HTG nodes to a maximum depth | 2 |
| `HyperTreeGridEvaluateCoarse` | HyperTreeGrid Evaluate Coarse | Evaluate the Value to Coarse Cells from those of children. | 3 |
| `HyperTreeGridGenerateFields` | HyperTreeGrid Generate Fields | Compute cell/field data arrays for HTG leaves | 9 |
| `HyperTreeGridGeometry` | HyperTreeGrid Geometry Filter | Generate external surface of a HTG. | 2 |
| `HyperTreeGridToDualGrid` | HyperTreeGrid To Dual Grid | Convert HyperTreeGrid to the dual UnstructuredGrid. | 1 |
| `HyperTreeGridToUnstructuredGrid` | HyperTreeGrid To UnstructuredGrid | Convert HyperTreeGrid to UnstructuredGrid. | 1 |
| `ImageBinaryThreshold` | Image Binary Threshold |  | 7 |
| `ImageClip` | Crop | Extract a volume of interest. | 2 |
| `ImageDataToAMR` | Image Data To AMR | Convert ImageData to AMR. | 4 |
| `ImageDataToPointSet` | Image Data to Point Set | Converts an Image Data to a Point Set | 1 |
| `ImageDataToUniformGrid` | Image Data To Uniform Grid | Create a uniform grid from an image data. | 3 |
| `ImageShrink` | Image Shrink | Subsample an image/volume. | 3 |
| `IntegrateAttributes` | Integrate Variables | Integrates over lines, surfaces or vectors. | 3 |
| `IntegrateFlowThroughSurface` | Surface Flow | This filter integrates flow through a surface. | 2 |
| `IntersectFragments` | Intersect Fragments | The Intersect Fragments filter perform geometric intersections on sets of fragments. | 3 |
| `IsoVolume` | Iso Volume | Extract cells that satisfy a threshold criterion. | 3 |
| `KMeans` | K Means | Compute a statistical model of a dataset and/or assess the dataset with a statistical model. | 9 |
| `LegacyParticlePath` | Legacy Particle Path | Trace Particle Paths through time in a vector field. | 11 |
| `LegacyStreakLine` | Legacy Streak Line | Trace Streak lines through time in a vector field. | 10 |
| `LinearCellExtrusionFilter` | Linear Cell Extrusion | Generate a linear swept surface. | 6 |
| `LinearExtrusionFilter` | Linear Extrusion | Generate a linear swept surface. | 5 |
| `LoopSubdivisionFilter` | Loop Subdivision | Create a higher resolution and smoother surface. | 2 |
| `MPIMoveData` | MPI Move Data |  | 3 |
| `MaskPoints` | Mask Points | Reduce the number of points. | 9 |
| `MaterialInterfaceFilter` | Material Interface Filter | The Material Interface filter finds volumes in the input data containing material above a certain material fraction. | 12 |
| `Median` | Median | Compute median values in a given neighborhood. | 3 |
| `MergeBlocks` | Merge Blocks | Appends vtkCompositeDataSet leaves into a single vtkUnstructuredGrid or vtkPolyData | 6 |
| `MergeTime` | Merge Time | Union or intersection of inputs timesteps, without duplicate | 5 |
| `MergeVectorComponents` | Merge Vector Components | Merge three 1-component arrays into one 3-component vector. | 6 |
| `MeshQuality` | Mesh Quality | Evaluate geometric mesh quality. | 8 |
| `MinMax` | Min Max |  | 2 |
| `MoleculeToLines` | Molecule To Lines | Convert a molecule into lines. | 1 |
| `MulticorrelativeStatistics` | Multicorrelative Statistics | Compute a statistical model of a dataset and/or assess the dataset with a statistical model. | 6 |
| `NormalGlyphs` | Normal Glyphs | Filter computing surface normals. | 5 |
| `OMETIFFChannelCalculator` | OME TIFF Channel Calculator |  | 22 |
| `OctreeImageToPointSet` | Octree Image to PointSet | Convert an octree image to point set. | 5 |
| `OutlineCornerFilter` | Outline Corners | Generates corners of a bounding box. | 2 |
| `OutlineFilter` | Outline | Generates a bounding box. | 1 |
| `OverlappingAMRLevelIds` | Overlapping AMR Level Ids | Generate point scalars from level. | 1 |
| `OverlappingCellsDetector` | Overlapping Cells Detector | Detects overlapping cells. | 2 |
| `PCANormalEstimation` | PCA Normal Estimation | Estimate normals using Principal Component Analysis. | 8 |
| `PCAStatistics` | Principal Component Analysis | Compute a statistical model of a dataset and/or assess the dataset with a statistical model. | 11 |
| `PVConnectivityFilter` | Connectivity | Find connected components. | 6 |
| `PVExtractSelection` | Extract Selection (internal) |  | 3 |
| `ParticlePath` | Particle Path | Trace Particle Paths through time in a vector field. | 10 |
| `ParticlePathLines` | Temporal Particles To Pathlines | Particle Pathlines | 7 |
| `ParticleTracer` | Particle Tracer | Trace Particles through time in a vector field. | 9 |
| `PartitionBalancer` | Partition Balancer | Evens the number of partitions across ranks | 2 |
| `PassArrays` | Pass Arrays | Pass specified point and cell data arrays. | 7 |
| `PassThrough` | Pass Through |  | 1 |
| `PerlinNoise` | Perlin Noise | Generate Perlin noise on a dataset. | 4 |
| `PlotAttributes` | Plot Data | Plot data arrays from the input | 1 |
| `PlotDataOverTime` | Plot Data Over Time |  | 3 |
| `PlotOnIntersectionCurves` | Plot On Intersection Curves | Extracts the edges in a 2D plane and plots them | 2 |
| `PlotOnSortedLines` | Plot On Sorted Lines |  | 1 |
| `PointAndCellIds` | Point And Cell Ids | Generate scalars from point and cell ids. | 5 |
| `PointDataToCellData` | Point Data to Cell Data | Convert point data to cell data. | 5 |
| `PointDatasetInterpolator` | Point Dataset Interpolator |  | 10 |
| `PointInterpolatorBase` | Point Interpolator |  | 9 |
| `PointLineInterpolator` | Point Line Interpolator |  | 10 |
| `PointPlaneInterpolator` | Point Plane Interpolator |  | 10 |
| `PointSetToMolecule` | Convert Into Molecule | Convert a point set into a molecule. | 3 |
| `PointSetToOctreeImage` | PointSet To Octree Image | Convert a point set to an octree image. | 10 |
| `PointVolumeInterpolator` | Point Volume Interpolator |  | 10 |
| `PointsMatchingTransformFilter` | Points Matching Transform |  | 4 |
| `PolylineLength` | Polyline Length | Appends Arc length for input poly lines. | 1 |
| `ProbeCustomLines` | Plot Over Lines From Custom Source |  | 11 |
| `ProbeLine` | Plot Over Line |  | 11 |
| `ProbePoint` | Probe Location | Sample data values at the points in a point cloud. | 5 |
| `ProcessIds` | Process Ids | Generate process id scalars | 3 |
| `ProgrammableAnnotation` | Programmable Annotation | Executes a python script to produce a text. | 5 |
| `ProgrammableFilter` | Programmable Filter | Executes a python script to produce data. | 9 |
| `PythonAnnotation` | Python Annotation | Evaluates a Python expression for a text annotation | 4 |
| `PythonCalculator` | Python Calculator | Evaluates a Python expression | 9 |
| `QuadraturePointInterpolator` | Interpolate to Quadrature Points | Create scalar/vector data arrays interpolated to quadrature points. | 2 |
| `QuadraturePointsGenerator` | Generate Quadrature Points | Create a point set with data at quadrature points. | 2 |
| `QuadratureSchemeDictionaryGenerator` | Generate Quadrature Scheme Dictionary | Generate quadrature scheme dictionaries in datasets that do not have them. | 1 |
| `QuadricClustering` | Quadric Clustering | Simplify polygonal models. | 7 |
| `QuadricDecimation` | Quadric Decimation | Reduce the number of trianges in a mesh. | 17 |
| `RandomAttributeGenerator` | Random Attributes | Creates random data attributes. | 8 |
| `RectilinearGridConnectivity` | Rectilinear Grid Connectivity | Parallel fragments extraction and attributes integration on rectilinear grids. | 5 |
| `RectilinearGridGeometryFilter` | Rectilinear Grid Geometry Filter | Extracts geometry for a rectilinear grid. | 1 |
| `RectilinearGridToPointSet` | Rectilinear Data to Point Set | Converts a rectilinear grid to an equivalent structured grid | 1 |
| `RedistributeDataSet` | Redistribute DataSet |  | 7 |
| `ReductionFilter` | Reduction Filter |  | 9 |
| `RemoveGhostInformation` | Remove Ghost Information | Removes ghost information. | 1 |
| `RenameArrays` | RenameArrays | Rename Data Arrays | 7 |
| `ResampleToImage` | Resample To Image | Sample attributes using a 3D image. | 4 |
| `ResampleToLine` | Resample To Line |  | 11 |
| `ResampleWithDataset` | Resample With Dataset | Sample data attributes at the points of a dataset. | 14 |
| `ReverseSense` | Reverse Sense | Reverse the ordering of vertices in polygons. | 3 |
| `RibbonFilter` | Ribbon | Create ribbon surfaces from lines. | 8 |
| `RotationalExtrusionFilter` | Rotational Extrusion | Generates a swept surface using a rotational path. | 7 |
| `RulerFilter` | Bounding Ruler | Create a line along the input to use as a ruler | 2 |
| `SPHDatasetInterpolator` | SPH Dataset Interpolator |  | 17 |
| `SPHInterpolatorBase` | SPH Interpolator |  | 15 |
| `SPHLineInterpolator` | SPH Line Interpolator |  | 16 |
| `SPHPlaneInterpolator` | SPH Plane Interpolator |  | 16 |
| `SPHVolumeInterpolator` | SPH Volume Interpolator |  | 16 |
| `ScatterPlot` | Scatter Plot | Creates a scatter plot from a dataset. | 1 |
| `ShrinkFilter` | Shrink | Shrink each input cell. | 2 |
| `SliceAlongPolyLine` | Slice Along PolyLine | Slice along the surface defined by sweeping a polyline parallel to the z-axis. | 3 |
| `SliceWithPlane` | Slice With Plane | Slice datasets with a plane. | 11 |
| `SmoothPolyDataFilter` | Smooth | Smooth a polygonal surface without adding more points. | 3 |
| `SpatioTemporalHarmonics` | Spatio Temporal Harmonics | Add a spatio-temporal harmonics array. | 2 |
| `StitchImageDataWithGhosts` | Stitch Image Data With Ghosts | Stitch Image Data With Ghosts. | 2 |
| `StreakLine` | Streak Line | Trace Streak lines through time in a vector field. | 9 |
| `StreamTracer` | Stream Tracer | Integrate streamlines in a vector field. | 17 |
| `Stripper` | Triangle Strips | Convert triangles into triangle strips. | 3 |
| `StructuredGridOutlineFilter` | Outline Curvilinear DataSet | Generates an outline. | 1 |
| `Subdivide` | Subdivide | Creates a surface with more triangles than the input. | 2 |
| `SurfaceNormals` | Surface Normals | Produce surface point normals. | 8 |
| `SurfaceTangents` | Surface Tangents | Produce surface point tangents. | 2 |
| `SurfaceVectors` | Surface Vectors | This filter constrains vectors to lie on a surface. | 3 |
| `SynchronizeTime` | Synchronize Time | Set 'close' time step values from the source to the input | 4 |
| `TableFFT` | Table FFT |  | 11 |
| `TableToPolyData` | Table To Points | Converts table to set of points. | 6 |
| `TableToStructuredGrid` | Table To Structured Grid | Converts a table to structured grid. | 6 |
| `TemporalArrayOperator` | Temporal Array Operator |  | 9 |
| `TemporalCache` | Temporal Cache | Caches data per time step. | 3 |
| `TemporalInterpolator` | Temporal Interpolator | Interpolate between time steps. | 5 |
| `TemporalShiftScale` | Temporal Shift Scale | Shift and scale time values. | 8 |
| `TemporalSmoothing` | Temporal Smoothing | Smooths a temporal input over a sliding temporal window. | 3 |
| `TemporalSnapToTimeStep` | Temporal Snap-to-Time-Step | Modifies the time range/steps of temporal data. | 3 |
| `TemporalStatistics` | Temporal Statistics | Compute Temporal Statistics | 5 |
| `TensorGlyph` | Tensor Glyph | This filter generates an ellipsoid, cuboid, cylinder or superquadric glyph at each point of the input data set. The glyphs are oriented and scaled according to eigenvalues and eigenvectors of tensor point data of the input data set. This filter supports symmetric tensors. Symmetric tensor components are expected to have the following order: XX, YY, ZZ, XY, YZ, XZ | 12 |
| `TensorPrincipalInvariants` | Tensor Principal Invariants | Computes tensor principal values and directions. | 6 |
| `TessellatorFilter` | Tessellate | Polygonalize a mesh. | 7 |
| `TextureMapToCylinder` | Texture Map to Cylinder | Generate texture coordinates by mapping points to cylinder. | 5 |
| `TextureMapToPlane` | Texture Map to Plane | Generate texture coordinates by mapping points to plane. | 5 |
| `TextureMapToSphere` | Texture Map to Sphere | Generate texture coordinates by mapping points to sphere. | 2 |
| `Threshold` | Threshold | Extract cells that satisfy a threshold criterion. | 11 |
| `ThresholdTable` | Threshold Table | Threshold table rows. | 5 |
| `TimeStepProgressFilter` | Time Step Progress Bar | Show data time step as progress bar. | 1 |
| `TimeToTextConvertor` | Annotate Time Filter | Show data time as text. | 4 |
| `TransformFilter` | Transform | Transform polygonal data. | 3 |
| `TransposeTable` | Transpose Table | Transpose a table. | 5 |
| `TriangleFilter` | Triangulate | Convert polygonal data to triangles. | 1 |
| `TubeFilter` | Tube | Convert lines into tubes. | 10 |
| `ValidateCells` | Validate Cells | Compute cell validities. | 1 |
| `VolumeOfRevolution` | Volume Of Revolution | Rotates an input geometry about a given axis by a sweep angle. | 5 |
| `VortexCores` | Vortex Cores | Compute vortex cores of a vector field | 4 |
| `WarpScalar` | Warp By Scalar | Warp point scalars into a spatial elevation plot. | 7 |
| `WarpVector` | Warp By Vector | Warp (displace) the geometry with a given vector field. | 3 |
| `YieldCriteria` | Yield Criteria | Computes yield criteria from tensors. | 8 |
| `YoungsMaterialInterface` | Youngs Material Interface | Youngs material interface reconstruction | 12 |

## File writers

43 entries: `CGNSWriter`, `CSVWriter`, `DataSetCSVWriter`, `DataSetWriter`, `EnSightWriter`, `ExodusIIWriter`, `HoudiniWriter`, `HyperTreeGridWriter`, `IOSSWriter`, `JPEGWriter`, `JSONImageWriter`, `MetaImageWriter`, `PDataSetWriterPolyData`, `PDataSetWriterUnstructuredGrid`, `PNGWriter`, `POBJWriter`, `PPLYWriter`, `PSTLWriter`, `SerialHTGMultiBlock`, `TIFFWriter`, `VTKHDFWriter`, `XMLHierarchicalBoxDataWriter`, `XMLImageDataWriter`, `XMLMultiBlockDataWriter`, `XMLPHyperTreeGridWriter`, `XMLPImageDataWriter`, `XMLPPartitionedDataSetWriter`, `XMLPPolyDataWriter`, `XMLPRectilinearGridWriter`, `XMLPStructuredGridWriter`, `XMLPTableWriter`, `XMLPUnstructuredGridWriter`, `XMLPVAnimationWriter`, `XMLPVDWriter`, `XMLPartitionedDataSetCollectionWriter`, `XMLPolyDataWriter`, `XMLRectilinearGridWriter`, `XMLStructuredGridWriter`, `XMLTableWriter`, `XMLUniformGridAMRWriter`, `XMLUnstructuredGridWriter`, `Xdmf3Writer`, `XdmfWriter`

## Image and data savers

20 entries: `CGNS`, `CSV`, `CinemaVolumetricPNG`, `HTG`, `IOSS`, `JPG`, `PLY`, `PNG`, `PlotlyJson`, `RecolorableImage`, `VTH`, `VTI`, `VTKHDF`, `VTM`, `VTP`, `VTPC`, `VTPD`, `VTR`, `VTS`, `VTU`

## Views

18 entries: `BoxChartView`, `ComparativeRenderView`, `ComparativeXYBarChartView`, `ComparativeXYChartView`, `ImageChartView`, `MultiSlice`, `OrthographicSliceView`, `ParallelCoordinatesChartView`, `PlotMatrixView`, `PythonView`, `QuartileChartView`, `RenderView`, `RenderViewWithEDL`, `SpreadSheetView`, `XYBarChartView`, `XYChartView`, `XYHistogramChartView`, `XYPointChartView`

## Ways to draw data

78 entries: `AMRRepresentation`, `BoxChartRepresentation`, `BoxWidgetRepresentation`, `CellGridAllCornersRepresentation`, `CellGridAllEdgesRepresentation`, `CellGridRepresentation`, `CellGridSurfaceRepresentation`, `CellGridSurfaceWithEdgesAndVerticesRepresentation`, `CellGridSurfaceWithEdgesRepresentation`, `ChartLogoRepresentation`, `ChartTextRepresentation`, `CompositeMultiSliceRepresentation`, `CompositeOrthographicSliceRepresentation`, `ContourWidgetRepresentation`, `CoordinateFrameWidgetRepresentation`, `DataLabelRepresentation`, `DisplaySizedImplicitPlaneWidgetRepresentation`, `DistanceWidgetRepresentation`, `EqualizerWidgetRepresentation`, `FastHyperTreeGridRepresentation`, `FeatureEdgesRepresentation`, `FourLinesWidgetRepresentation`, `FrustumWidget`, `GeometryRepresentation`, `GeometrySliceRepresentation`, `Glyph3DRepresentation`, `GridAxesRepresentation`, `HandleWidgetRepresentation`, `HistogramChartRepresentation`, `HyperTreeGridRepresentation`, `ImageChartRepresentation`, `ImageSliceRepresentation`, `ImplicitAnnulusWidgetRepresentation`, `ImplicitConeWidgetRepresentation`, `ImplicitCylinderWidgetRepresentation`, `ImplicitFrustumWidgetRepresentation`, `ImplicitPlaneWidgetRepresentation`, `LightWidgetRepresentation`, `LineSourceWidgetRepresentation`, `LineWidgetRepresentation`, `LogoSourceRepresentation`, `LogoWidgetRepresentation`, `MoleculeRepresentation`, `OutlineRepresentation`, `PVMoleculeRepresentation`, `ParallelCoordinatesRepresentation`, `PlotMatrixRepresentation`, `PlotMatrixRepresentationBase`, `PointGaussianRepresentation`, `PolarAxesRepresentation`, `PolyLineWidgetRepresentation`, `ProgressBarSourceRepresentation`, `ProgressBarWidgetRepresentation`, `ProtractorRepresentation`, `PythonRepresentation`, `QuartileChartRepresentation`, `RectilinearGridRepresentation`, `RulerSourceRepresentation`, `ScalarBarWidgetRepresentation`, `SelectionRepresentation`, `SliderWidgetRepresentation`, `SphereWidgetRepresentation`, `SplineWidgetRepresentation`, `SpreadSheetRepresentation`, `StructuredGridRepresentation`, `StructuredGridVolumeRepresentation`, `SurfaceLICRepresentation`, `SurfaceRepresentation`, `TextSourceRepresentation`, `TextWidgetRepresentation`, `UniformGridRepresentation`, `UniformGridVolumeRepresentation`, `UnstructuredGridRepresentation`, `UnstructuredGridVolumeRepresentation`, `XYBarChartRepresentation`, `XYChartRepresentation`, `XYChartRepresentationBase`, `XYPointChartRepresentation`

