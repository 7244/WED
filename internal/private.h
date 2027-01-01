void
_RemoveLine(
  LineReference_t LineReference
){
  auto Line = &LineList[LineReference];
  Line->CharacterList.Close();
  LineList.unlrec(LineReference);
}

void
_MoveCharacterToBeginOfLine(
  _Line_t *srcLine, LineReference_t srcLineReference,
  CharacterReference_t srcCharacterReference, _Character_t *srcCharacter,
  _Line_t *dstLine, LineReference_t dstLineReference
){
  auto dstCharacterReference = dstLine->CharacterList.NewNode();
  dstLine->CharacterList.linkNext(dstLine->CharacterList.src, dstCharacterReference);
  auto dstCharacter = &dstLine->CharacterList[dstCharacterReference];
  _MoveAllCursors(
    srcLineReference, srcCharacterReference,
    dstLineReference, dstCharacterReference
  );
  srcLine->TotalWidth -= srcCharacter->width;
  dstLine->TotalWidth += srcCharacter->width;
  dstCharacter->width = srcCharacter->width;
  dstCharacter->data = srcCharacter->data;
  srcLine->CharacterList.unlrec(srcCharacterReference);
}
void _MoveCharacterToEndOfLine(
  _Line_t *srcLine, LineReference_t srcLineReference,
  CharacterReference_t srcCharacterReference, _Character_t *srcCharacter,
  _Line_t *dstLine, LineReference_t dstLineReference
){
  auto dstCharacterReference = dstLine->CharacterList.NewNode();
  dstLine->CharacterList.linkPrev(dstLine->CharacterList.dst, dstCharacterReference);
  auto dstCharacter = &dstLine->CharacterList[dstCharacterReference];
  _MoveAllCursors(
    srcLineReference, srcCharacterReference,
    dstLineReference, dstCharacterReference
  );
  srcLine->TotalWidth -= srcCharacter->width;
  dstLine->TotalWidth += srcCharacter->width;
  dstCharacter->width = srcCharacter->width;
  dstCharacter->data = srcCharacter->data;
  srcLine->CharacterList.unlrec(srcCharacterReference);
}

void _MoveCursorFreeStyle(
  Cursor_t *Cursor,
  LineReference_t dstLineReference,
  CharacterReference_t dstCharacterReference
){
  Cursor->FreeStyle.LineReference = dstLineReference;
  Cursor->FreeStyle.CharacterReference = dstCharacterReference;
}
/* begin of line after wrap is same position as end of previous line */
void _BeginOfWrapToPrevLine(
  LineReference_t *LineReference,
  CharacterReference_t *CharacterReference
){
  while(*CharacterReference == LineList[*LineReference].CharacterList.src){
    auto PrevLineReference = LineList.GetNodeByReference(*LineReference)->PrevNodeReference;
    if(PrevLineReference == LineList.src || LineList[PrevLineReference].IsEndLine){
      return;
    }
    *LineReference = PrevLineReference;
    *CharacterReference = LineList[PrevLineReference].CharacterList.GetNodeLast();
  }
}
void _CursorConvertEmptySelectionToFreeStyle(Cursor_t *Cursor){
  auto Selection = Cursor->Selection;
  for(auto i = 2; i--;){
    _BeginOfWrapToPrevLine(&Selection.LineReference[i], &Selection.CharacterReference[i]);
  }
  if(
    Selection.LineReference[0] == Selection.LineReference[1] &&
    Selection.CharacterReference[0] == Selection.CharacterReference[1]
  ){
    _CursorConvertSelectionToFreeStyle(Cursor, 1);
  }
}
void _MoveCursorSelection(
  Cursor_t *Cursor,
  LineReference_t dstLineReference,
  CharacterReference_t dstCharacterReference
){
  Cursor->Selection.LineReference[1] = dstLineReference;
  Cursor->Selection.CharacterReference[1] = dstCharacterReference;
  _CursorConvertEmptySelectionToFreeStyle(Cursor);
}

void _MoveAllCursors(
  LineReference_t srcLineReference,
  CharacterReference_t srcCharacterReference,
  LineReference_t dstLineReference,
  CharacterReference_t dstCharacterReference
){
  auto CursorReference = CursorList.GetNodeFirst();
  while(CursorReference != CursorList.dst){
    auto CursorNode = CursorList.GetNodeByReference(CursorReference);
    auto Cursor = &CursorNode->data;
    switch(Cursor->type){
      case CursorType::FreeStyle:{
        if(
          Cursor->FreeStyle.LineReference == srcLineReference &&
          Cursor->FreeStyle.CharacterReference == srcCharacterReference
        ){
          _MoveCursorFreeStyle(Cursor, dstLineReference, dstCharacterReference);
        }
        break;
      }
      case CursorType::Selection:{
        for(auto i = 2; i--;){
          if(
            Cursor->Selection.LineReference[i] == srcLineReference &&
            Cursor->Selection.CharacterReference[i] == srcCharacterReference
          ){
            Cursor->Selection.LineReference[i] = dstLineReference;
            Cursor->Selection.CharacterReference[i] = dstCharacterReference;
          }
        }
        if(
          Cursor->Selection.LineReference[0] == Cursor->Selection.LineReference[1] &&
          Cursor->Selection.CharacterReference[0] == Cursor->Selection.CharacterReference[1]
        ){
          _CursorConvertSelectionToFreeStyle(Cursor, 0);
        }
        break;
      }
    }
    CursorReference = CursorNode->NextNodeReference;
  }
}

void _RemoveCharacter_Safe(
  LineReference_t LineReference,
  _Line_t *Line,
  CharacterReference_t CharacterReference,
  _Character_t *Character
){
  auto dstCharacterReference = Line->CharacterList.GetNodeByReference(CharacterReference)->PrevNodeReference;
  _MoveAllCursors(LineReference, CharacterReference, LineReference, dstCharacterReference);

  Line->TotalWidth -= Character->width;
  Line->CharacterList.unlrec(CharacterReference);
}
void _RemoveCharacter_Unsafe(
  _Line_t *Line,
  CharacterReference_t CharacterReference,
  _Character_t *Character
){
  Line->TotalWidth -= Character->width;
  Line->CharacterList.unlrec(CharacterReference);
}

/* returns 0 if left is possible */
bool _GetLineAndCharacterOfLeft(
  LineReference_t srcLineReference,
  _LineList_Node_t *srcLineNode,
  CharacterReference_t srcCharacterReference,
  LineReference_t *dstLineReference,
  _Line_t **dstLine,
  CharacterReference_t *dstCharacterReference
){
  auto srcLine = &srcLineNode->data;
  if(srcCharacterReference == srcLine->CharacterList.src){
    /* its begin of line. can we go up? */
    auto PrevLineReference = srcLineNode->PrevNodeReference;
    if(PrevLineReference != LineList.src){
      auto PrevLine = &LineList[PrevLineReference];
      *dstLineReference = PrevLineReference;
      *dstLine = PrevLine;
      *dstCharacterReference = PrevLine->CharacterList.GetNodeLast();
      if(!PrevLine->IsEndLine){
        /* line is wrapped. there is no endline to pass so pass last character */
        *dstCharacterReference = PrevLine->CharacterList.GetNodeByReference(*dstCharacterReference)->PrevNodeReference;
      }
      return 0;
    }
    else{
      /* we are already in top */
      return 1;
    }
  }
  else{
    *dstLineReference = srcLineReference;
    *dstLine = srcLine;
    *dstCharacterReference = srcLine->CharacterList.GetNodeByReference(srcCharacterReference)->PrevNodeReference;
    return 0;
  }
}
void _GetLineAndCharacterOfLeft_Unsafe(
  LineReference_t srcLineReference,
  _LineList_Node_t *srcLineNode,
  CharacterReference_t srcCharacterReference,
  LineReference_t *dstLineReference,
  _Line_t **dstLine,
  CharacterReference_t *dstCharacterReference
){
  auto srcLine = &srcLineNode->data;
  if(srcCharacterReference == srcLine->CharacterList.src){
    /* its begin of line. can we go up? */
    auto PrevLineReference = srcLineNode->PrevNodeReference;
    auto PrevLine = &LineList[PrevLineReference];
    *dstLineReference = PrevLineReference;
    *dstLine = PrevLine;
    *dstCharacterReference = PrevLine->CharacterList.GetNodeLast();
  }
  else{
    *dstLineReference = srcLineReference;
    *dstLine = srcLine;
    *dstCharacterReference = srcLine->CharacterList.GetNodeByReference(srcCharacterReference)->PrevNodeReference;
  }
}
/* returns 0 if right is possible */
bool _GetLineAndCharacterOfRight(
  LineReference_t srcLineReference,
  _LineList_Node_t *srcLineNode,
  CharacterReference_t srcCharacterReference,
  LineReference_t *dstLineReference,
  _Line_t **dstLine,
  CharacterReference_t *dstCharacterReference
){
  auto srcLine = &srcLineNode->data;
  auto NextCharacterReference = srcLine->CharacterList.GetNodeByReference(srcCharacterReference)->NextNodeReference;
  if(NextCharacterReference == srcLine->CharacterList.dst){
    /* its end of line. can we go up? */
    auto NextLineReference = srcLineNode->NextNodeReference;
    if(NextLineReference != LineList.dst){
      auto NextLine = &LineList[NextLineReference];
      *dstLineReference = NextLineReference;
      *dstLine = NextLine;
      if(srcLine->IsEndLine){
        *dstCharacterReference = NextLine->CharacterList.src;
      }
      else{
        /* line is wrapped. there is no endline to pass so pass first character */
        *dstCharacterReference = NextLine->CharacterList.GetNodeFirst();
      }
      return 0;
    }
    else{
      /* we are already in bottom */
      return 1;
    }
  }
  else{
    *dstLineReference = srcLineReference;
    *dstLine = srcLine;
    *dstCharacterReference = NextCharacterReference;
    return 0;
  }
}

uint32_t
_GetLineIndexByLineReference(
  LineReference_t LineReference,
  LineReference_t StartLineReference
){
  uint32_t r = 0; /* TODO need type */
  while(StartLineReference != LineReference){
    StartLineReference = LineList.GetNodeByReference(StartLineReference)->NextNodeReference;
    r++;
  }
  return r;
}
uint32_t
_GetCharacterIndexByCharacterReference(
  LineReference_t LineReference,
  CharacterReference_t CharacterReference,
  CharacterReference_t StartCharacterReference
){
  auto Line = &LineList[LineReference];
  uint32_t r = 0; /* TODO need type */
  while(StartCharacterReference != CharacterReference){
    StartCharacterReference = Line->CharacterList.GetNodeByReference(StartCharacterReference)->NextNodeReference;
    r++;
  }
  return r;
}

/* this function able to change LineList pointers */
/* returns 0 if success */
bool _OpenExtraLine(
  LineReference_t LineReference,
  LineReference_t *NextLineReference,
  _LineList_Node_t **NextLineNode
){
  if(LineList.Usage() == LineLimit){
    if(LineList.GetNodeLast() == LineReference){
      return 1;
    }
  }
  *NextLineReference = LineList.NewNode();
  LineList.linkNext(LineReference, *NextLineReference);
  *NextLineNode = LineList.GetNodeByReference(*NextLineReference);
  auto NextLine = &(*NextLineNode)->data;
  NextLine->TotalWidth = 0;
  auto Line = &LineList[LineReference];
  if(Line->IsEndLine){
    Line->IsEndLine = 0;
    NextLine->IsEndLine = 1;
  }
  else{
    NextLine->IsEndLine = 0;
  }
  NextLine->CharacterList.Open();
  if(LineList.Usage() > LineLimit){
    auto LastLineReference = LineList.GetNodeLast();
    auto LastLineNode = LineList.GetNodeByReference(LastLineReference);
    auto LastLine = &LastLineNode->data;
    auto LastPrevLineReference = LastLineNode->PrevNodeReference;
    auto LastPrevLine = &LineList[LastPrevLineReference];

    /* no need to check is it had earlier or not */
    LastPrevLine->IsEndLine = 1;

    auto LastPrevLineLastCharacterReference = LastPrevLine->CharacterList.GetNodeLast();
    _BeginOfWrapToPrevLine(&LastPrevLineReference, &LastPrevLineLastCharacterReference);
    auto LastLineCharacterReference = LastLine->CharacterList.src;
    while(LastLineCharacterReference != LastLine->CharacterList.dst){
      _MoveAllCursors(LastLineReference, LastLineCharacterReference, LastPrevLineReference, LastPrevLineLastCharacterReference);
      LastLineCharacterReference = LastLine->CharacterList.GetNodeByReference(LastLineCharacterReference)->NextNodeReference;
    }
    _RemoveLine(LastLineReference);
  }
  return 0;
}

bool
_IsLineMembersFit(
  uint32_t CharacterAmount, /* TOOD need type */
  WED_set_WidthType WidthAmount
){
  /* needed. prevents infinite loop. */
  if(CharacterAmount <= 1){
    return 1;
  }

  if(CharacterAmount > LineCharacterLimit){
    return 0;
  }
  if(WidthAmount > LineWidth){
    return 0;
  }
  return 1;
}
bool _IsLineFit(
  _Line_t *Line
){
  return _IsLineMembersFit(Line->CharacterList.Usage(), Line->TotalWidth);
}
bool _CanCharacterFitLine(
  _Line_t *Line,
  _Character_t *Character
){
  return _IsLineMembersFit(Line->CharacterList.Usage() + 1, Line->TotalWidth + Character->width);
}
CharacterReference_t _LastCharacterReferenceThatFitsToLine(LineReference_t LineReference){
  auto Line = &LineList[LineReference];
  auto CharacterAmount = Line->CharacterList.Usage();
  auto WidthAmount = Line->TotalWidth;
  auto CharacterReference = Line->CharacterList.GetNodeLast();
  while(1){
    if(CharacterReference == Line->CharacterList.src){
      return CharacterReference;
    }
    auto CharacterNode = Line->CharacterList.GetNodeByReference(CharacterReference);
    auto Character = &CharacterNode->data;
    if(_IsLineMembersFit(CharacterAmount, WidthAmount)){
      return CharacterReference;
    }
    CharacterAmount -= 1;
    WidthAmount -= Character->width;
    CharacterReference = CharacterNode->PrevNodeReference;
  }
}

void _SlideToNext(LineReference_t LineReference, _LineList_Node_t *LineNode){
  begin:
  LineReference_t NextLineReference;
  _LineList_Node_t *NextLineNode;
  bool IsLoopEntered = !_IsLineFit(&LineNode->data);
  if(IsLoopEntered && !LineNode->data.IsEndLine){
    NextLineReference = LineNode->NextNodeReference;
    _MoveAllCursors(
      NextLineReference, LineList[NextLineReference].CharacterList.src,
      LineReference, LineNode->data.CharacterList.GetNodeLast()
    );
  }
  while(!_IsLineFit(&LineNode->data)){
    if(LineNode->data.IsEndLine){
      /* if line has endline we need to create new line to slide */
      if(_OpenExtraLine(LineReference, &NextLineReference, &NextLineNode)){
        auto dstCharacterReference = _LastCharacterReferenceThatFitsToLine(LineReference);
        auto srcCharacterReference = LineNode->data.CharacterList.GetNodeLast();
        do{
          auto srcCharacterNode = LineNode->data.CharacterList.GetNodeByReference(srcCharacterReference);
          _MoveAllCursors(LineReference, srcCharacterReference, LineReference, dstCharacterReference);
          auto srcCharacterReference_temp = srcCharacterNode->PrevNodeReference;
          _RemoveCharacter_Unsafe(&LineNode->data, srcCharacterReference, &srcCharacterNode->data);
          srcCharacterReference = srcCharacterReference_temp;
        }while(srcCharacterReference != dstCharacterReference);
        return;
      }
      /* that function maybe changed line address so lets get it again */
      LineNode = LineList.GetNodeByReference(LineReference);
    }
    else{
      NextLineReference = LineNode->NextNodeReference;
      NextLineNode = LineList.GetNodeByReference(NextLineReference);
    }
    auto CharacterReference = LineNode->data.CharacterList.GetNodeLast();
    auto Character = &LineNode->data.CharacterList[CharacterReference];
    _MoveCharacterToBeginOfLine(
      &LineNode->data,
      LineReference,
      CharacterReference,
      Character,
      &NextLineNode->data,
      NextLineReference
    );
  }
  if(IsLoopEntered){
    LineReference = NextLineReference;
    LineNode = NextLineNode;
    goto begin;
  }
}

void _LineSlideBackFromNext(
  LineReference_t LineReference,
  _LineList_Node_t *LineNode,
  LineReference_t NextLineReference,
  _LineList_Node_t *NextLineNode
){
  Begin:
  auto NextCharacterReference = NextLineNode->data.CharacterList.GetNodeFirst();
  if(
    NextCharacterReference == NextLineNode->data.CharacterList.dst ||
    _CanCharacterFitLine(&LineNode->data, &NextLineNode->data.CharacterList[NextCharacterReference])
  ){
    _MoveAllCursors(
      NextLineReference, NextLineNode->data.CharacterList.src,
      LineReference, LineNode->data.CharacterList.GetNodeLast()
    );
  }
  NextCharacter:
  NextCharacterReference = NextLineNode->data.CharacterList.GetNodeFirst();
  if(NextCharacterReference == NextLineNode->data.CharacterList.dst){
    bool IsEndLine = NextLineNode->data.IsEndLine;
    _RemoveLine(NextLineReference);
    if(IsEndLine){
      LineNode->data.IsEndLine = 1;
      return;
    }
    else{
      NextLineReference = LineNode->NextNodeReference;
      NextLineNode = LineList.GetNodeByReference(NextLineReference);
      goto Begin;
    }
  }
  auto NextCharacterNode = NextLineNode->data.CharacterList.GetNodeByReference(NextCharacterReference);
  auto NextCharacter = &NextCharacterNode->data;
  if(_CanCharacterFitLine(&LineNode->data, NextCharacter)){
    _MoveCharacterToEndOfLine(&NextLineNode->data, NextLineReference, NextCharacterReference, NextCharacter, &LineNode->data, LineReference);
    goto NextCharacter;
  }
  if(NextLineNode->data.IsEndLine){
    return;
  }
  LineReference = NextLineReference;
  LineNode = NextLineNode;
  NextLineReference = LineNode->NextNodeReference;
  NextLineNode = LineList.GetNodeByReference(NextLineReference);
  goto Begin;
}

void _LineIsDecreased(LineReference_t LineReference, _LineList_Node_t *LineNode){
  /* deleted characters can leave selections empty */
  auto CursorReference = CursorList.GetNodeFirst();
  while(CursorReference != CursorList.dst){
    auto CursorNode = CursorList.GetNodeByReference(CursorReference);
    if(CursorNode->data.type == CursorType::Selection){
      _CursorConvertEmptySelectionToFreeStyle(&CursorNode->data);
    }
    CursorReference = CursorNode->NextNodeReference;
  }

  auto PrevLineReference = LineNode->PrevNodeReference;
  if(PrevLineReference != LineList.src){
    auto PrevLineNode = LineList.GetNodeByReference(PrevLineReference);
    if(PrevLineNode->data.IsEndLine){
      goto ToNext;
    }
    _LineSlideBackFromNext(PrevLineReference, PrevLineNode, LineReference, LineNode);
  }
  else{
    ToNext:
    if(LineNode->data.IsEndLine){
      return;
    }
    auto NextLineReference = LineNode->NextNodeReference;
    auto NextLineNode = LineList.GetNodeByReference(NextLineReference);
    _LineSlideBackFromNext(LineReference, LineNode, NextLineReference, NextLineNode);
  }
}

void _LineIsIncreased(LineReference_t LineReference, _LineList_Node_t *LineNode){
  _LineIsDecreased(LineReference, LineNode);
  _SlideToNext(LineReference, LineNode);
}

void _CursorIsTriggered(Cursor_t *Cursor){
  /* this function must be called when something is changed or could change */
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      Cursor->FreeStyle.PreferredWidth = -1;
      break;
    }
    case CursorType::Selection:{
      Cursor->Selection.PreferredWidth = -1;
      break;
    }
  }
}

CharacterReference_t _GetCharacterFromLineByWidth(
  _Line_t *Line,
  uint32_t Width /* TODO need type */
){
  uint32_t iWidth = 0; /* TODO need type */
  auto CharacterReference = Line->CharacterList.src;
  while(1){
    auto NextCharacterReference = Line->CharacterList.GetNodeByReference(CharacterReference)->NextNodeReference;
    if(NextCharacterReference == Line->CharacterList.dst){
      return CharacterReference;
    }
    else{
      auto NextCharacter = &Line->CharacterList[NextCharacterReference];
      if((iWidth + NextCharacter->width) >= Width){
        /* we need to return Character or NextCharacter depends about how close to Width */
        auto CurrentDiff = Width - iWidth;
        auto NextDiff = iWidth + NextCharacter->width - Width;
        if(CurrentDiff <= NextDiff){
          return CharacterReference;
        }
        else{
          return NextCharacterReference;
        }
      }
      else{
        /* lets loop more */
        iWidth += NextCharacter->width;
        CharacterReference = NextCharacterReference;
      }
    }
  }
}

uint32_t _CalculatePositionOfCharacterInLine(_Line_t *Line, CharacterReference_t pCharacterReference){
  uint32_t Width = 0; /* TODO need type */
  auto CharacterReference = Line->CharacterList.GetNodeFirst();
  while(1){
    auto CharacterNode = Line->CharacterList.GetNodeByReference(CharacterReference);
    auto Character = &CharacterNode->data;
    Width += Character->width;
    if(CharacterReference == pCharacterReference){
      break;
    }
    CharacterReference = CharacterNode->NextNodeReference;
  }
  return Width;
}

void _CalculatePreferredWidthIfNeeded(
  _Line_t *Line,
  CharacterReference_t CharacterReference,
  uint32_t *PreferredWidth
){
  if(*PreferredWidth != -1){
    /* no need */
    return;
  }
  if(CharacterReference == Line->CharacterList.src){
    /* cursor is in begin so PreferredWidth must be 0 */
    *PreferredWidth = 0;
  }
  else{
    *PreferredWidth = _CalculatePositionOfCharacterInLine(
      Line,
      CharacterReference
    );
  }
}

void _CursorConvertFreeStyleToSelection(
  Cursor_t *Cursor,
  LineReference_t LineReference,
  CharacterReference_t CharacterReference,
  uint32_t PreferredWidth
){
  if(
    Cursor->FreeStyle.LineReference == LineReference &&
    Cursor->FreeStyle.CharacterReference == CharacterReference
  ){
    return;
  }
  Cursor->type = CursorType::Selection;
  Cursor->Selection.PreferredWidth = PreferredWidth;
  Cursor->Selection.LineReference[0] = Cursor->FreeStyle.LineReference;
  Cursor->Selection.CharacterReference[0] = Cursor->FreeStyle.CharacterReference;
  Cursor->Selection.LineReference[1] = LineReference;
  Cursor->Selection.CharacterReference[1] = CharacterReference;
  _CursorConvertEmptySelectionToFreeStyle(Cursor);
}

void _CursorConvertSelectionToFreeStyle(Cursor_t *Cursor, bool Direction){
  Cursor->type = CursorType::FreeStyle;
  auto LineReference = Cursor->Selection.LineReference[Direction];
  auto CharacterReference = Cursor->Selection.CharacterReference[Direction];
  auto PreferredWidth = Cursor->Selection.PreferredWidth;
  Cursor->FreeStyle.LineReference = LineReference;
  Cursor->FreeStyle.CharacterReference = CharacterReference;
  Cursor->FreeStyle.PreferredWidth = PreferredWidth;
}

void _CursorDeleteSelectedAndMakeCursorFreeStyle(Cursor_t *Cursor){
  bool Direction;
  LineReference_t LineReference0;
  LineReference_t LineReference;
  if(Cursor->Selection.LineReference[0] != Cursor->Selection.LineReference[1]){
    /* lets compare lines */
    if(LineList.IsNodeReferenceFronter(
      Cursor->Selection.LineReference[0],
      Cursor->Selection.LineReference[1])
    ){
      LineReference0 = Cursor->Selection.LineReference[1];
      LineReference = Cursor->Selection.LineReference[0];
      Direction = 1;
    }
    else{
      LineReference0 = Cursor->Selection.LineReference[0];
      LineReference = Cursor->Selection.LineReference[1];
      Direction = 0;
    }
  }
  else{
    /* lets compare characters */
    LineReference0 = Cursor->Selection.LineReference[0];
    LineReference = Cursor->Selection.LineReference[0];
    auto Line = &LineList[Cursor->Selection.LineReference[0]];
    if(Line->CharacterList.IsNodeReferenceFronter(
      Cursor->Selection.CharacterReference[0],
      Cursor->Selection.CharacterReference[1])
    ){
      Direction = 1;
    }
    else{
      Direction = 0;
    }
  }
  auto CharacterReference0 = Cursor->Selection.CharacterReference[Direction];
  auto CharacterReference = Cursor->Selection.CharacterReference[Direction ^ 1];
  _CursorConvertSelectionToFreeStyle(Cursor, Direction);
  while(1){
    auto LineNode = LineList.GetNodeByReference(LineReference);
    auto Line = &LineNode->data;
    auto Character = &Line->CharacterList[CharacterReference];
    _MoveAllCursors(
      LineReference,
      CharacterReference,
      LineReference0,
      CharacterReference0
    );
    LineReference_t dstLineReference;
    _Line_t *dstLine;
    CharacterReference_t dstCharacterReference;
    if(CharacterReference != Line->CharacterList.src){
      _GetLineAndCharacterOfLeft_Unsafe(
        LineReference,
        LineNode,
        CharacterReference,
        &dstLineReference,
        &dstLine,
        &dstCharacterReference
      );
      _RemoveCharacter_Unsafe(Line, CharacterReference, Character);
      if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
        /* we did reach where we go */
        _LineIsDecreased(LineReference, LineNode);
        return;
      }
    }
    else{
      /* we need to delete something from previous line */
      BeginOfCharacterReferenceIsFirst:
      dstLineReference = LineNode->PrevNodeReference;
      dstLine = &LineList[dstLineReference];
      dstCharacterReference = dstLine->CharacterList.GetNodeLast();
      if(dstLine->IsEndLine == 1){
        if(dstLine->CharacterList.Usage() == 0){
          /* lets delete line */
          _MoveAllCursors(
            dstLineReference,
            dstCharacterReference,
            LineReference,
            CharacterReference
          );
          _RemoveLine(dstLineReference);
          if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
            /* we did reach where we go */
            _LineIsDecreased(LineReference, LineNode);
            return;
          }
          goto BeginOfCharacterReferenceIsFirst;
        }
        else{
          dstLine->IsEndLine = 0;
          if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
            /* we did reach where we go */
            _LineIsDecreased(LineReference, LineNode);
            return;
          }
        }
      }
      else{
        /* nothing to delete */
        if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
          /* we did reach where we go */
          _LineIsDecreased(LineReference, LineNode);
          return;
        }
      }
    }
    if(LineReference != dstLineReference){
      /* we got other line */
      LineReference = dstLineReference;
    }
    CharacterReference = dstCharacterReference;
  }
}
