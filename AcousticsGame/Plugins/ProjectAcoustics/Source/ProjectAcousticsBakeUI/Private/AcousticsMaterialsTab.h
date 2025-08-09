// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once
#include "Widgets/SCompoundWidget.h"
#include "Runtime/Core/Public/Containers/Array.h"
#include "FMaterialRow.h"
#include "AcousticsMaterialLibrary.h"

class SAcousticsMaterialsTab : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAcousticsMaterialsTab)
    {
    }
    SLATE_END_ARGS()

    /** SCompoundWidget functions */
    void Construct(const FArguments& InArgs);

    void PublishMaterialLibrary();
    void UpdateUEMaterials();

    static FName ColumnNameMaterial;
    static FName ColumnNameAcoustics;
    static FName ColumnNameAbsorption;

private:
    TSharedRef<ITableRow>
    OnGenerateRowForMaterialList(TSharedPtr<MaterialItem> InItem, const TSharedRef<STableViewBase>& OwnerTable);
    void OnRowSelectionChanged(TSharedPtr<MaterialItem> InItem, ESelectInfo::Type SelectInfo);
    void AddNewUEMaterial(UMaterialInterface* newMaterial, TArray<uint32>& previouslyAddedIDs);
    void InitKnownMaterialsList();

    TArray<TSharedPtr<TritonAcousticMaterial>> m_ComboboxMaterialsList;
    TArray<TritonAcousticMaterial> m_KnownMaterials;
    TArray<TritonMaterialCode> m_KnownMaterialCodes;
    TArray<TSharedPtr<MaterialItem>> m_Items;
    TSharedPtr<SListView<TSharedPtr<MaterialItem>>> m_ListView;
};
