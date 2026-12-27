import json
from paraview import servermanager as sm, simple
import paraview
from paraview import vtk
pxm=sm.ProxyManager()
out={}
for g in ["sources","filters","readers","writers","views","representations","extract_writers","animation","screenshot_writers","internal_filters"]:
    d=pxm.SMProxyManager.GetProxyDefinitionManager(); it=d.NewSingleGroupIterator(g); it.InitTraversal(); L=[]
    while not it.IsDoneWithTraversal():
        L.append(it.GetProxyName()); it.GoToNextItem()
    out[g]=sorted(set(L))
det={}
for g in ["sources","filters"]:
    for n in out[g]:
        try:
            p=pxm.SMProxyManager.GetPrototypeProxy(g,n)
            h=p.GetDocumentation(); 
            k=0; pi=p.NewPropertyIterator(); pi.Begin()
            while not pi.IsAtEnd(): k+=1; pi.Next()
            dep = p.GetDeprecated() if hasattr(p,"GetDeprecated") else False
            det[g+"/"+n]=[p.GetXMLLabel(),(h.GetShortHelp() or "") if h else "",k,bool(dep)]
        except Exception as e: det[g+"/"+n]=[str(e)]
ex={}
json.dump([paraview.__version__,vtk.vtkVersion().GetVTKVersion(),out,det],open("pv.json","w"))
print(paraview.__version__,vtk.vtkVersion().GetVTKVersion(),{k:len(v) for k,v in out.items()})
