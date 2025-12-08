# DNA Extension Presentation Files

This directory contains comprehensive presentation materials for the DNA Extension project in **English**.

## Files Included

### 1. DNA_Extension_Presentation.pptx
**Main PowerPoint presentation** - Ready to use!
- **Format:** Microsoft PowerPoint (PPTX)
- **Slides:** 22 professionally formatted slides
- **Content:** Complete project overview with code examples

#### How to Use:
- **Windows/Mac:** Open with Microsoft PowerPoint or LibreOffice Impress
- **Linux:** Use LibreOffice Impress or OnlyOffice
- **Online:** Upload to Google Slides or Microsoft PowerPoint Online

### 2. DNA_Extension_Presentation.md
**Markdown version** of the presentation
- **Format:** Markdown with slide separators (`---`)
- **Use case:** Easy to edit, version control friendly
- **Can be converted to:** PowerPoint, PDF, HTML, etc.

#### How to Convert Markdown to PowerPoint:
```bash
# Using Pandoc (recommended)
pandoc DNA_Extension_Presentation.md -o presentation.pptx

# Or online tools:
# - https://www.markdowntopdf.com/
# - https://dillinger.io/
```

### 3. generate_presentation.py
**Python script** to regenerate the PowerPoint
- Useful if you want to customize the presentation
- Requires: `pip install python-pptx`

#### How to Regenerate:
```bash
python3 generate_presentation.py
```

## Presentation Structure

The presentation covers all aspects of the DNA Extension project:

### Section 1: Introduction (Slides 1-3)
- Title slide
- Project overview and key benefits
- Problem statement and motivation

### Section 2: Technical Details (Slides 4-5)
- Three custom data types (dna, kmer, qkmer)
- Technical implementation and architecture
- Technology stack

### Section 3: Features & Operations (Slides 6-9)
- Basic DNA operations (complement, reverse, length)
- Advanced operations (reverse complement, GC content, k-mers)
- Pattern matching with IUPAC codes
- Performance indexing (SP-GiST)

### Section 4: Installation & Usage (Slides 10-12)
- Build from source
- Docker installation
- Importing real NCBI data

### Section 5: Applications & Demos (Slides 13-15)
- Real-world use cases
- Complete workflow examples
- K-mer frequency analysis

### Section 6: Performance & Comparison (Slides 16-18)
- Performance benchmarks
- Key advantages
- Comparison with alternatives

### Section 7: Future & Conclusion (Slides 19-22)
- Future roadmap
- Best practices
- Conclusion and summary
- Contact information

## Presentation Tips

### For Technical Audiences:
- Focus on slides 4-9 (technical implementation)
- Demonstrate code examples on slides 6-7, 9, 14-15
- Emphasize performance benefits (slide 16)

### For Business/Research Audiences:
- Focus on slides 1-3 (motivation)
- Highlight use cases (slide 13)
- Show comparison with alternatives (slide 18)

### For Demos:
- Use the Docker installation (slide 11)
- Run examples from slides 14-15
- Show real data import process (slide 12)

## Customization

### To Customize the PowerPoint:
1. Open `DNA_Extension_Presentation.pptx` in PowerPoint
2. Edit slides as needed
3. Save your changes

### To Customize via Script:
1. Edit `generate_presentation.py`
2. Modify content in the `create_presentation()` function
3. Run: `python3 generate_presentation.py`

### To Customize Markdown:
1. Edit `DNA_Extension_Presentation.md`
2. Convert to PowerPoint using Pandoc

## Additional Resources

### Related Files in Repository:
- `README.md` - Project documentation
- `demo.sql` - Demo SQL scripts
- `demo_real.sql` - Real data examples
- `Dockerfile` - Container setup

### External Resources:
- GitHub Repository: https://github.com/Ethanrogge/dna_ext
- PostgreSQL Documentation: https://www.postgresql.org/docs/
- IUPAC Codes Reference: https://www.bioinformatics.org/sms/iupac.html

## Presentation Delivery Suggestions

### Time Allocations:
- **15-minute version:** Slides 1-3, 4, 6-7, 10, 13, 21-22
- **30-minute version:** All slides with brief explanations
- **45-minute version:** All slides with detailed examples and Q&A

### Demo Recommendations:
1. Have Docker container ready before presentation
2. Prepare sample queries in advance
3. Show real-time query results
4. Compare performance with and without indexes

### Q&A Preparation:
Common questions to prepare for:
- How does it compare to storing DNA as text?
- What's the maximum sequence length?
- Can it handle protein sequences?
- What about sequence alignment?
- Is it production-ready?

## Support

For questions or issues with the presentation:
- Open an issue on GitHub
- Contact via repository

## License

These presentation materials are part of the DNA Extension project.
Feel free to use and modify for your presentations.

---

**Created:** December 2025
**Language:** English
**Format:** PowerPoint (PPTX) and Markdown (MD)
**Slides:** 22
**Purpose:** Professional presentation of the DNA Extension project
