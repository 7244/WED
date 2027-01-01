void
open(
  uint32_t p_LineHeight,
  WED_set_WidthType p_LineWidth,
  uint32_t p_LineLimit,
  uint32_t p_LineCharacterLimit
){
  LineList.Open();
  CursorList.Open();
  if(p_LineHeight == 0){
    __abort();
  }
  LineHeight = p_LineHeight;
  LineWidth = p_LineWidth;
  if(p_LineLimit == 0){
    __abort();
  }
  LineLimit = p_LineLimit;
  LineCharacterLimit = p_LineCharacterLimit;

  auto LineReference = LineList.NewNodeFirst();
  auto Line = &LineList[LineReference];
  Line->TotalWidth = 0;
  Line->IsEndLine = 1;
  Line->CharacterList.Open();
}
void
close(
){
  CursorList.Close();
  auto LineReference = LineList.GetNodeFirst();
  while(LineReference != LineList.dst){
    auto LineNode = LineList.GetNodeByReference(LineReference);
    auto Line = &LineNode->data;
    Line->CharacterList.Close();
    LineReference = LineNode->NextNodeReference;
  }
  LineList.Close();
}

/* O(LineNumber) */
LineReference_t
GetLineReferenceByLineIndex(
  uint32_t LineNumber
){
  if(LineNumber >= LineList.Usage()){
    LineNumber = LineList.Usage() - 1;
  }
  auto LineReference = LineList.GetNodeByReference(LineList.src)->NextNodeReference;
  for(; LineNumber; LineNumber--){
    LineReference = LineList.GetNodeByReference(LineReference)->NextNodeReference;
  }
  return LineReference;
}

uint32_t
GetLineIndexByLineReference(
  LineReference_t LineReference
){
  return _GetLineIndexByLineReference(LineReference, LineList.GetNodeFirst());
}
uint32_t
GetCharacterIndexByCharacterReference(
  LineReference_t LineReference,
  CharacterReference_t CharacterReference
){
  return _GetCharacterIndexByCharacterReference(
    LineReference,
    CharacterReference,
    LineList[LineReference].CharacterList.src
  );
}

void
EndLine(
  CursorReference_t CursorReference
){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      break;
    }
    case CursorType::Selection:{
      _CursorDeleteSelectedAndMakeCursorFreeStyle(Cursor);
      break;
    }
  }
  auto LineReference = Cursor->FreeStyle.LineReference;
  if(Cursor->FreeStyle.CharacterReference == LineList[LineReference].CharacterList.src){
    auto PrevLineReference = LineList.GetNodeByReference(LineReference)->PrevNodeReference;
    if(PrevLineReference != LineList.src && LineList[PrevLineReference].IsEndLine == 0){
      LineList[PrevLineReference].IsEndLine = 1;
      return;
    }
  }
  if(
    LineList[LineReference].IsEndLine == 0 &&
    Cursor->FreeStyle.CharacterReference == LineList[LineReference].CharacterList.GetNodeLast()
  ){
    auto NextLineReference = LineList.GetNodeByReference(LineReference)->NextNodeReference;
    LineList[LineReference].IsEndLine = 1;
    _MoveCursorFreeStyle(Cursor, NextLineReference, LineList[NextLineReference].CharacterList.src);
    return;
  }
  if(LineList.Usage() == LineLimit){
    return;
  }
  auto NextLineReference = LineList.NewNode();
  LineList.linkNext(LineReference, NextLineReference);
  auto Line = &LineList[LineReference];
  auto NextLineNode = LineList.GetNodeByReference(NextLineReference);
  auto NextLine = &NextLineNode->data;
  NextLine->TotalWidth = 0;
  NextLine->IsEndLine = Line->IsEndLine;
  NextLine->CharacterList.Open();
  Line->IsEndLine = 1;
  auto CharacterReference = Line->CharacterList.GetNodeByReference(Cursor->FreeStyle.CharacterReference)->NextNodeReference;
  while(CharacterReference != Line->CharacterList.dst){
    auto Character = &Line->CharacterList[CharacterReference];
    _MoveCharacterToEndOfLine(
      Line,
      LineReference,
      CharacterReference,
      Character,
      NextLine,
      NextLineReference
    );
    CharacterReference = Line->CharacterList.GetNodeByReference(Cursor->FreeStyle.CharacterReference)->NextNodeReference;
  }
  _MoveCursorFreeStyle(Cursor, NextLineReference, NextLine->CharacterList.src);
  _LineIsDecreased(NextLineReference, NextLineNode);
}

void MoveCursorFreeStyleToLeft(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      _Line_t *Line;
      auto CharacterReference = Cursor->FreeStyle.CharacterReference;
      if(_GetLineAndCharacterOfLeft(
        LineReference,
        LineNode,
        CharacterReference,
        &LineReference,
        &Line,
        &CharacterReference)
      ){
        return;
      }
      _MoveCursorFreeStyle(Cursor, LineReference, CharacterReference);
      break;
    }
    case CursorType::Selection:{
      _CursorConvertSelectionToFreeStyle(Cursor, 1);
      break;
    }
  }
}
void MoveCursorFreeStyleToRight(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      _Line_t *Line;
      auto CharacterReference = Cursor->FreeStyle.CharacterReference;
      if(_GetLineAndCharacterOfRight(
        LineReference,
        LineNode,
        CharacterReference,
        &LineReference,
        &Line,
        &CharacterReference)
      ){
        return;
      }
      _MoveCursorFreeStyle(Cursor, LineReference, CharacterReference);
      break;
    }
    case CursorType::Selection:{
      _CursorConvertSelectionToFreeStyle(Cursor, 0);
      break;
    }
  }
}

void MoveCursorSelectionToLeft(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto CharacterReference = Cursor->FreeStyle.CharacterReference;
      LineReference_t LeftLineReference;
      _Line_t *LeftLine;
      if(_GetLineAndCharacterOfLeft(
        LineReference,
        LineNode,
        CharacterReference,
        &LeftLineReference,
        &LeftLine,
        &CharacterReference
      )){
        return;
      }
      _CursorConvertFreeStyleToSelection(Cursor, LeftLineReference, CharacterReference, -1);
      break;
    }
    case CursorType::Selection:{
      auto LineReference = &Cursor->Selection.LineReference[1];
      auto CharacterReference = &Cursor->Selection.CharacterReference[1];
      auto LineNode = LineList.GetNodeByReference(*LineReference);
      LineReference_t LeftLineReference;
      _Line_t *LeftLine;
      CharacterReference_t LeftCharacterReference;
      if(_GetLineAndCharacterOfLeft(
        *LineReference,
        LineNode,
        *CharacterReference,
        &LeftLineReference,
        &LeftLine,
        &LeftCharacterReference
      )){
        return;
      }
      _MoveCursorSelection(Cursor, LeftLineReference, LeftCharacterReference);
      break;
    }
  }
}
void MoveCursorSelectionToRight(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto CharacterReference = Cursor->FreeStyle.CharacterReference;
      LineReference_t RightLineReference;
      _Line_t *RightLine;
      if(_GetLineAndCharacterOfRight(
        LineReference,
        LineNode,
        CharacterReference,
        &RightLineReference,
        &RightLine,
        &CharacterReference
      )){
        return;
      }
      _CursorConvertFreeStyleToSelection(Cursor, RightLineReference, CharacterReference, -1);
      break;
    }
    case CursorType::Selection:{
      auto LineReference = &Cursor->Selection.LineReference[1];
      auto CharacterReference = &Cursor->Selection.CharacterReference[1];
      auto LineNode = LineList.GetNodeByReference(*LineReference);
      LineReference_t RightLineReference;
      _Line_t *RightLine;
      CharacterReference_t RightCharacterReference;
      if(_GetLineAndCharacterOfRight(
        *LineReference,
        LineNode,
        *CharacterReference,
        &RightLineReference,
        &RightLine,
        &RightCharacterReference
      )){
        return;
      }
      _MoveCursorSelection(Cursor, RightLineReference, RightCharacterReference);
      break;
    }
  }
}

void MoveCursorFreeStyleToUp(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto Line = &LineNode->data;
      _CalculatePreferredWidthIfNeeded(
        Line,
        Cursor->FreeStyle.CharacterReference,
        &Cursor->FreeStyle.PreferredWidth
      );
      auto PrevLineReference = LineNode->PrevNodeReference;
      if(PrevLineReference == LineList.src){
        /* we already in top */
        return;
      }
      auto PrevLine = &LineList[PrevLineReference];
      auto dstCharacterReference = _GetCharacterFromLineByWidth(PrevLine, Cursor->FreeStyle.PreferredWidth);
      _MoveCursorFreeStyle(Cursor, PrevLineReference, dstCharacterReference);
      break;
    }
    case CursorType::Selection:{
      _CursorConvertSelectionToFreeStyle(Cursor, 1);
      break;
    }
  }
}
void MoveCursorFreeStyleToDown(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto Line = &LineNode->data;
      _CalculatePreferredWidthIfNeeded(
        Line,
        Cursor->FreeStyle.CharacterReference,
        &Cursor->FreeStyle.PreferredWidth
      );
      auto NextLineReference = LineNode->NextNodeReference;
      if(NextLineReference == LineList.dst){
        /* we already in bottom */
        return;
      }
      auto NextLine = &LineList[NextLineReference];
      auto dstCharacterReference = _GetCharacterFromLineByWidth(NextLine, Cursor->FreeStyle.PreferredWidth);
      _MoveCursorFreeStyle(Cursor, NextLineReference, dstCharacterReference);
      break;
    }
    case CursorType::Selection:{
      _CursorConvertSelectionToFreeStyle(Cursor, 0);
      break;
    }
  }
}

void MoveCursorSelectionToUp(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto Line = &LineNode->data;
      _CalculatePreferredWidthIfNeeded(
        Line,
        Cursor->FreeStyle.CharacterReference,
        &Cursor->FreeStyle.PreferredWidth
      );
      auto PrevLineReference = LineNode->PrevNodeReference;
      if(PrevLineReference == LineList.src){
        /* we already in top */
        return;
      }
      auto PrevLine = &LineList[PrevLineReference];
      auto dstCharacterReference = _GetCharacterFromLineByWidth(PrevLine, Cursor->FreeStyle.PreferredWidth);
      _CursorConvertFreeStyleToSelection(
        Cursor,
        PrevLineReference,
        dstCharacterReference,
        Cursor->FreeStyle.PreferredWidth
      );
      break;
    }
    case CursorType::Selection:{
      auto LineReference = &Cursor->Selection.LineReference[1];
      auto CharacterReference = &Cursor->Selection.CharacterReference[1];
      auto LineNode = LineList.GetNodeByReference(*LineReference);
      auto Line = &LineNode->data;
      _CalculatePreferredWidthIfNeeded(
        Line,
        *CharacterReference,
        &Cursor->Selection.PreferredWidth
      );
      auto PrevLineReference = LineNode->PrevNodeReference;
      if(PrevLineReference == LineList.src){
        /* we already in top */
        return;
      }
      auto PrevLine = &LineList[PrevLineReference];
      auto dstCharacterReference = _GetCharacterFromLineByWidth(PrevLine, Cursor->Selection.PreferredWidth);
      _MoveCursorSelection(Cursor, PrevLineReference, dstCharacterReference);
      break;
    }
  }
}
void MoveCursorSelectionToDown(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto Line = &LineNode->data;
      _CalculatePreferredWidthIfNeeded(
        Line,
        Cursor->FreeStyle.CharacterReference,
        &Cursor->FreeStyle.PreferredWidth
      );
      auto NextLineReference = LineNode->NextNodeReference;
      if(NextLineReference == LineList.dst){
        /* we already in bottom */
        return;
      }
      auto NextLine = &LineList[NextLineReference];
      auto dstCharacterReference = _GetCharacterFromLineByWidth(NextLine, Cursor->FreeStyle.PreferredWidth);
      _CursorConvertFreeStyleToSelection(
        Cursor,
        NextLineReference,
        dstCharacterReference,
        Cursor->FreeStyle.PreferredWidth
      );
      break;
    }
    case CursorType::Selection:{
      auto LineReference = &Cursor->Selection.LineReference[1];
      auto CharacterReference = &Cursor->Selection.CharacterReference[1];
      auto LineNode = LineList.GetNodeByReference(*LineReference);
      auto Line = &LineNode->data;
      _CalculatePreferredWidthIfNeeded(
        Line,
        *CharacterReference,
        &Cursor->Selection.PreferredWidth
      );
      auto NextLineReference = LineNode->NextNodeReference;
      if(NextLineReference == LineList.dst){
        /* we already in bottom */
        return;
      }
      auto NextLine = &LineList[NextLineReference];
      auto dstCharacterReference = _GetCharacterFromLineByWidth(NextLine, Cursor->Selection.PreferredWidth);
      _MoveCursorSelection(Cursor, NextLineReference, dstCharacterReference);
      break;
    }
  }
}

void
AddCharacterToCursor(
  CursorReference_t CursorReference,
  CharacterData_t data,
  WED_set_WidthType width
){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      break;
    }
    case CursorType::Selection:{
      _CursorDeleteSelectedAndMakeCursorFreeStyle(Cursor);
      break;
    }
  }
  auto LineReference = Cursor->FreeStyle.LineReference;
  auto LineNode = LineList.GetNodeByReference(LineReference);
  auto Line = &LineNode->data;
  auto CharacterReference = Line->CharacterList.NewNode();
  Line->CharacterList.linkNext(Cursor->FreeStyle.CharacterReference, CharacterReference);
  auto Character = &Line->CharacterList[CharacterReference];
  Character->width = width;
  Character->data = data;
  Line->TotalWidth += width;
  _MoveCursorFreeStyle(Cursor, LineReference, CharacterReference);
  _LineIsIncreased(LineReference, LineNode);
}

void DeleteCharacterFromCursor(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto Line = &LineNode->data;
      auto CharacterReference = Cursor->FreeStyle.CharacterReference;
      if(CharacterReference == Line->CharacterList.src){
        /* nothing to delete but can we delete something from previous line? */
        auto PrevLineReference = LineNode->PrevNodeReference;
        if(PrevLineReference != LineList.src){
          auto PrevLineNode = LineList.GetNodeByReference(PrevLineReference);
          auto PrevLine = &PrevLineNode->data;
          if(PrevLine->IsEndLine){
            _MoveAllCursors(
              LineReference,
              Line->CharacterList.src,
              PrevLineReference,
              PrevLine->CharacterList.GetNodeLast()
            );
            PrevLine->IsEndLine = 0;
            _LineIsDecreased(PrevLineReference, PrevLineNode);
            return;
          }
          else{
            CharacterReference = PrevLine->CharacterList.GetNodeLast();
            auto Character = &PrevLine->CharacterList[CharacterReference];
            _RemoveCharacter_Safe(
              PrevLineReference,
              PrevLine,
              CharacterReference,
              Character
            );
            _LineIsDecreased(PrevLineReference, PrevLineNode);
          }
        }
        else{
          /* previous line doesnt exists at all */
          return;
        }
      }
      else{
        auto Character = &Line->CharacterList[CharacterReference];
        _RemoveCharacter_Safe(LineReference, Line, CharacterReference, Character);
        _LineIsDecreased(LineReference, LineNode);
      }
      break;
    }
    case CursorType::Selection:{
      _CursorDeleteSelectedAndMakeCursorFreeStyle(Cursor);
      break;
    }
  }
}

void DeleteCharacterFromCursorRight(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto Line = &LineNode->data;
      auto CharacterReference = Line->CharacterList.GetNodeByReference(Cursor->FreeStyle.CharacterReference)->NextNodeReference;
      if(CharacterReference == Line->CharacterList.dst){
        /* we are in end of line */
        auto NextLineReference = LineNode->NextNodeReference;
        if(Line->IsEndLine == 1){
          /* lets delete endline */
          if(NextLineReference != LineList.dst){
            auto NextLine = &LineList[NextLineReference];
            if(NextLine->CharacterList.Usage()){
              Line->IsEndLine = 0;
              _LineIsDecreased(LineReference, LineNode);
            }
            else{
              /* next line doesnt have anything so lets just Unlink it */
              _MoveAllCursors(
                NextLineReference,
                NextLine->CharacterList.src,
                LineReference,
                Cursor->FreeStyle.CharacterReference
              );
              _RemoveLine(NextLineReference);
            }
            return;
          }
          else{
            /* this is last line so we cant delete it */
            return;
          }
        }
        else{
          /* lets get nextline and delete first character of it */
          auto NextLineNode = LineList.GetNodeByReference(NextLineReference);
          auto NextLine = &NextLineNode->data;
          CharacterReference = NextLine->CharacterList.GetNodeFirst();
          auto Character = &NextLine->CharacterList[CharacterReference];
          _RemoveCharacter_Safe(NextLineReference, NextLine, CharacterReference, Character);
          _LineIsDecreased(NextLineReference, NextLineNode);
        }
      }
      else{
        auto Character = &Line->CharacterList[CharacterReference];
        _RemoveCharacter_Safe(LineReference, Line, CharacterReference, Character);
        _LineIsDecreased(LineReference, LineNode);
      }
      break;
    }
    case CursorType::Selection:{
      _CursorDeleteSelectedAndMakeCursorFreeStyle(Cursor);
      break;
    }
  }
}

void MoveCursorFreeStyleToBeginOfLine(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      break;
    }
    case CursorType::Selection:{
      _CursorConvertSelectionToFreeStyle(Cursor, 1);
      break;
    }
  }
  auto Line = &LineList[Cursor->FreeStyle.LineReference];
  Cursor->FreeStyle.CharacterReference = Line->CharacterList.src;
}
void MoveCursorFreeStyleToEndOfLine(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      break;
    }
    case CursorType::Selection:{
      _CursorConvertSelectionToFreeStyle(Cursor, 1);
      break;
    }
  }
  auto Line = &LineList[Cursor->FreeStyle.LineReference];
  Cursor->FreeStyle.CharacterReference = Line->CharacterList.GetNodeLast();
}

void MoveCursorSelectionToBeginOfLine(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto Line = &LineList[LineReference];
      auto FirstCharacterReference = Line->CharacterList.src;
      _CursorConvertFreeStyleToSelection(Cursor, LineReference, FirstCharacterReference, -1);
      break;
    }
    case CursorType::Selection:{
      auto LineReference = Cursor->Selection.LineReference[1];
      auto Line = &LineList[LineReference];
      auto FirstCharacterReference = Line->CharacterList.src;
      _MoveCursorSelection(Cursor, LineReference, FirstCharacterReference);
      break;
    }
  }
}
void MoveCursorSelectionToEndOfLine(CursorReference_t CursorReference){
  auto Cursor = &CursorList[CursorReference];
  _CursorIsTriggered(Cursor);
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      auto LineReference = Cursor->FreeStyle.LineReference;
      auto Line = &LineList[LineReference];
      auto LastCharacterReference = Line->CharacterList.GetNodeLast();
      _CursorConvertFreeStyleToSelection(Cursor, LineReference, LastCharacterReference, -1);
      break;
    }
    case CursorType::Selection:{
      auto LineReference = Cursor->Selection.LineReference[1];
      auto Line = &LineList[LineReference];
      auto LastCharacterReference = Line->CharacterList.GetNodeLast();
      _MoveCursorSelection(Cursor, LineReference, LastCharacterReference);
      break;
    }
  }
}

void GetLineAndCharacter(
  LineReference_t HintLineReference,
  uint32_t y, /* TOOD */
  WED_set_WidthType x,
  LineReference_t *LineReference, /* w */
  CharacterReference_t *CharacterReference /* w */
){
  y /= LineHeight;
  while(y--){
    HintLineReference = LineList.GetNodeByReference(HintLineReference)->NextNodeReference;
    if(HintLineReference == LineList.dst){
      HintLineReference = LineList.GetNodeByReference(HintLineReference)->PrevNodeReference;
      x = 0xffffffff;
      break;
    }
  }
  auto Line = &LineList[HintLineReference];
  *CharacterReference = _GetCharacterFromLineByWidth(Line, x);
  *LineReference = HintLineReference;
}

void ConvertCursorToSelection(
  CursorReference_t CursorReference,
  LineReference_t LineReference0,
  CharacterReference_t CharacterReference0,
  LineReference_t LineReference1,
  CharacterReference_t CharacterReference1
){
  auto Cursor = &CursorList[CursorReference];
  if(LineReference0 == LineReference1 && CharacterReference0 == CharacterReference1){
    /* source and destination is same */
    Cursor->type = CursorType::FreeStyle;
    Cursor->FreeStyle.LineReference = LineReference0;
    Cursor->FreeStyle.CharacterReference = CharacterReference0;
    Cursor->FreeStyle.PreferredWidth = -1;
  }
  else{
    Cursor->type = CursorType::Selection;
    Cursor->Selection.LineReference[0] = LineReference0;
    Cursor->Selection.CharacterReference[0] = CharacterReference0;
    Cursor->Selection.LineReference[1] = LineReference1;
    Cursor->Selection.CharacterReference[1] = CharacterReference1;
    Cursor->Selection.PreferredWidth = -1;
  }
}

CursorReference_t
cursor_open(
){
  auto LineReference = LineList.GetNodeByReference(LineList.src)->NextNodeReference;
  auto Line = &LineList[LineReference];

  auto CursorReference = CursorList.NewNodeLast();
  auto Cursor = &CursorList[CursorReference];
  Cursor->type = CursorType::FreeStyle;
  Cursor->FreeStyle.LineReference = LineReference;
  Cursor->FreeStyle.PreferredWidth = -1;
  Cursor->FreeStyle.CharacterReference = Line->CharacterList.src;
  return CursorReference;
}
void cursor_close(CursorReference_t CursorReference){
  CursorList.unlrec(CursorReference);
}

/* triggers width change for all lines */
void NowAllCharacterSizesAre(bool Smaller){
  if(Smaller){
    auto LineReference = LineList.GetNodeFirst();
    while(LineReference != LineList.dst){
      auto LineNode = LineList.GetNodeByReference(LineReference);
      _LineIsIncreased(LineReference, LineNode);

      /* maybe _LineIsIncreased is changed pointers so lets renew LineNode */
      LineNode = LineList.GetNodeByReference(LineReference);

      LineReference = LineNode->NextNodeReference;
    }
  }
  else{
    auto LineReference = LineList.GetNodeFirst();
    while(LineReference != LineList.dst){
      auto LineNode = LineList.GetNodeByReference(LineReference);
      auto PrevLineReference = LineNode->PrevNodeReference;
      _LineIsDecreased(LineReference, LineNode);

      /* TODO this is old code. are you sure about current line can be erased from _LineIsDecreased() ? */
      /* since we start looping from first line it should be imposible */
      auto PrevLineNode = LineList.GetNodeByReference(PrevLineReference);
      if(PrevLineNode->NextNodeReference != LineReference){
        LineNode = PrevLineNode;
      }

      LineReference = LineNode->NextNodeReference;
    }
  }
}

void SetLineWidth(WED_set_WidthType p_LineWidth){
  if(p_LineWidth == LineWidth){
    return;
  }
  bool wib = p_LineWidth < LineWidth;
  LineWidth = p_LineWidth;
  NowAllCharacterSizesAre(wib);
}

struct CursorInformation_t{
  CursorType type;
  union{
    struct{
      LineReference_t LineReference;
      CharacterReference_t CharacterReference;
    }FreeStyle;
    struct{
      LineReference_t LineReference[2];
      CharacterReference_t CharacterReference[2];
    }Selection;
  };
};
void
GetCursorInformation(
  CursorReference_t CursorReference,
  CursorInformation_t *CursorInformation /* w */
){
  auto Cursor = &CursorList[CursorReference];
  CursorInformation->type = Cursor->type;
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      CursorInformation->FreeStyle.LineReference = Cursor->FreeStyle.LineReference;
      CursorInformation->FreeStyle.CharacterReference = Cursor->FreeStyle.CharacterReference;
      break;
    }
    case CursorType::Selection:{
      CursorInformation->Selection.LineReference[0] = Cursor->Selection.LineReference[0];
      CursorInformation->Selection.LineReference[1] = Cursor->Selection.LineReference[1];
      CursorInformation->Selection.CharacterReference[0] = Cursor->Selection.CharacterReference[0];
      CursorInformation->Selection.CharacterReference[1] = Cursor->Selection.CharacterReference[1];
      break;
    }
  }
}

struct ExportLine_t{
  _CharacterList_t *CharacterList;
  CharacterReference_t CharacterReference;
};
void
ExportLine_init(
  ExportLine_t *ExportLine,
  LineReference_t LineReference
){
  auto Line = &LineList[LineReference];
  ExportLine->CharacterList = &Line->CharacterList;
  ExportLine->CharacterReference = Line->CharacterList.GetNodeFirst();
}
bool
ExportLine(
  ExportLine_t *ExportLine,
  CharacterReference_t *CharacterReference
){
  if(ExportLine->CharacterReference == ExportLine->CharacterList->dst){
    return false;
  }
  *CharacterReference = ExportLine->CharacterReference;
  ExportLine->CharacterReference = ExportLine->CharacterList->GetNodeByReference(ExportLine->CharacterReference)->NextNodeReference;
  return true;
}

CharacterData_t *
GetDataOfCharacter(
  LineReference_t LineReference,
  CharacterReference_t CharacterReference
){
  auto Line = &LineList[LineReference];
  return &Line->CharacterList[CharacterReference].data;
}

LineReference_t GetFirstLineID(){
  return LineList.GetNodeFirst();
}
LineReference_t GetLastLineID(){
  return LineList.GetNodeLast();
}

/* doesnt check rules */
void
SetCharacterWidth_Silent(
  LineReference_t LineID,
  CharacterReference_t CharacterID,
  WED_set_WidthType Width
){
  auto Line = &LineList[LineID];
  Line->TotalWidth -= Line->CharacterList[CharacterID].width;
  Line->TotalWidth += Line->CharacterList[CharacterID].width = Width;
}

/* line iterate */
struct li_t{
  _WED_P(t) *wed;
  LineReference_t id;

  li_t(_WED_P(t) *p_wed){
    wed = p_wed;
    id = wed->LineList.GetNodeFirst();
  }
  bool operator()(){
    return id != wed->LineList.dst;
  }
  void it(){
    id = id.Next(&wed->LineList);
  }
};

/* character iterate */
struct ci_t{
  CharacterReference_t id;
  _Line_t *Line;

  ci_t(_WED_P(t) *wed, LineReference_t LineID){
    Line = &wed->LineList[LineID];
    id = Line->CharacterList.GetNodeFirst();
  }
  bool operator()(){
    return id != Line->CharacterList.dst;
  }
  void it(){
    id = id.Next(&Line->CharacterList);
  }
};
