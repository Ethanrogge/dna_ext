#!/usr/bin/env python3
"""
Generate PowerPoint presentation for DNA Extension project

Dependencies:
    - python-pptx: Install with 'pip install python-pptx'

Usage:
    python3 generate_presentation.py

Output:
    Creates DNA_Extension_Presentation.pptx in the same directory as this script
"""

import os
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.enum.text import PP_ALIGN
from pptx.dml.color import RGBColor

def create_presentation():
    """
    Create the DNA Extension PowerPoint presentation with 22 slides
    
    Returns:
        Presentation: A python-pptx Presentation object with all slides configured
    """
    prs = Presentation()
    prs.slide_width = Inches(10)
    prs.slide_height = Inches(7.5)
    
    # Define color scheme
    BLUE = RGBColor(0, 102, 204)
    DARK_BLUE = RGBColor(0, 51, 102)
    GREEN = RGBColor(34, 139, 34)
    
    def add_title_slide(title, subtitle=""):
        slide = prs.slides.add_slide(prs.slide_layouts[6])  # Blank layout
        
        # Title
        title_box = slide.shapes.add_textbox(Inches(0.5), Inches(2.5), Inches(9), Inches(1))
        title_frame = title_box.text_frame
        title_frame.text = title
        p = title_frame.paragraphs[0]
        p.alignment = PP_ALIGN.CENTER
        p.font.size = Pt(54)
        p.font.bold = True
        p.font.color.rgb = DARK_BLUE
        
        # Subtitle
        if subtitle:
            subtitle_box = slide.shapes.add_textbox(Inches(0.5), Inches(3.8), Inches(9), Inches(0.8))
            subtitle_frame = subtitle_box.text_frame
            subtitle_frame.text = subtitle
            p = subtitle_frame.paragraphs[0]
            p.alignment = PP_ALIGN.CENTER
            p.font.size = Pt(32)
            p.font.color.rgb = BLUE
    
    def add_content_slide(title, content_items):
        slide = prs.slides.add_slide(prs.slide_layouts[6])
        
        # Title
        title_box = slide.shapes.add_textbox(Inches(0.5), Inches(0.4), Inches(9), Inches(0.8))
        title_frame = title_box.text_frame
        title_frame.text = title
        p = title_frame.paragraphs[0]
        p.font.size = Pt(40)
        p.font.bold = True
        p.font.color.rgb = DARK_BLUE
        
        # Content
        content_box = slide.shapes.add_textbox(Inches(0.8), Inches(1.5), Inches(8.5), Inches(5.5))
        tf = content_box.text_frame
        tf.word_wrap = True
        
        for i, item in enumerate(content_items):
            if i > 0:
                p = tf.add_paragraph()
            else:
                p = tf.paragraphs[0]
            
            p.text = item
            p.level = 0
            p.font.size = Pt(20)
            p.space_after = Pt(12)
            
            if item.startswith('•') or item.startswith('-'):
                p.level = 1
                p.font.size = Pt(18)
    
    def add_code_slide(title, code_text, description=""):
        slide = prs.slides.add_slide(prs.slide_layouts[6])
        
        # Title
        title_box = slide.shapes.add_textbox(Inches(0.5), Inches(0.4), Inches(9), Inches(0.8))
        title_frame = title_box.text_frame
        title_frame.text = title
        p = title_frame.paragraphs[0]
        p.font.size = Pt(36)
        p.font.bold = True
        p.font.color.rgb = DARK_BLUE
        
        # Description
        if description:
            desc_box = slide.shapes.add_textbox(Inches(0.8), Inches(1.3), Inches(8.5), Inches(0.6))
            desc_frame = desc_box.text_frame
            desc_frame.text = description
            p = desc_frame.paragraphs[0]
            p.font.size = Pt(16)
            start_y = 2.0
        else:
            start_y = 1.5
        
        # Code
        code_box = slide.shapes.add_textbox(Inches(0.8), Inches(start_y), Inches(8.5), Inches(5))
        code_frame = code_box.text_frame
        code_frame.text = code_text
        code_frame.word_wrap = True
        for paragraph in code_frame.paragraphs:
            paragraph.font.name = 'Courier New'
            paragraph.font.size = Pt(14)
            paragraph.font.color.rgb = RGBColor(0, 0, 0)
    
    # Slide 1: Title
    add_title_slide(
        "DNA Extension for PostgreSQL",
        "Advanced DNA Sequence Analysis in Database"
    )
    
    # Slide 2: Overview
    add_content_slide("Overview", [
        "What is DNA Extension?",
        "• A PostgreSQL extension written in C",
        "• Introduces custom data types for DNA sequence analysis",
        "",
        "Key Benefits:",
        "• Store and analyze DNA sequences natively",
        "• High-performance operations on genomic data",
        "• Seamless integration with PostgreSQL",
        "• Support for pattern matching with IUPAC codes",
        "• Advanced indexing for fast searches"
    ])
    
    # Slide 3: Motivation
    add_content_slide("Project Motivation", [
        "The Problem:",
        "• Genomic data is growing exponentially",
        "• Traditional text storage is inefficient",
        "• Complex queries require specialized tools",
        "• Data transfer between database and tools is costly",
        "",
        "The Solution:",
        "• Native DNA types in PostgreSQL",
        "• Optimized storage and encoding",
        "• Fast pattern matching with SP-GiST indexes",
        "• In-database analysis without data export"
    ])
    
    # Slide 4: Architecture
    add_content_slide("Three Custom Data Types", [
        "1. dna Type",
        "• Variable-length DNA sequences",
        "• Supports bases: A, C, G, T",
        "• Use case: Store complete gene sequences",
        "",
        "2. kmer Type",
        "• Fixed-length subsequences (max 32 bases)",
        "• Compact 2-bit encoding per base",
        "• Use case: Fast sequence searching and indexing",
        "",
        "3. qkmer Type",
        "• Query k-mer with IUPAC ambiguous bases",
        "• Supports wildcards (N, R, Y, W, S, M, K)",
        "• Use case: Flexible sequence queries"
    ])
    
    # Slide 5: Technical Implementation
    add_content_slide("Technical Implementation", [
        "Core Components:",
        "• dna.c - Variable-length DNA type",
        "• kmer.c - Fixed k-mer type",
        "• qkmer.c - Query k-mer with IUPAC",
        "• kmer_btree.c - B-tree indexing",
        "• kmer_spgist.c - SP-GiST indexing",
        "",
        "Technology Stack:",
        "• Language: C",
        "• Database: PostgreSQL 17",
        "• Build System: Make with PGXS",
        "• Containerization: Docker"
    ])
    
    # Slide 6: Basic Operations
    add_code_slide("DNA Operations - Basic Functions", 
        "-- Create DNA sequence\n"
        "SELECT 'ATGCATGC'::dna;\n\n"
        "-- Length of sequence\n"
        "SELECT length('ATGCATGC'::dna);\n\n"
        "-- Complement\n"
        "SELECT dna_complement('ATG'::dna);\n"
        "-- Result: TAC\n\n"
        "-- Reverse\n"
        "SELECT dna_reverse('ATG'::dna);\n"
        "-- Result: GTA"
    )
    
    # Slide 7: Advanced Operations
    add_code_slide("DNA Operations - Advanced",
        "-- Reverse complement\n"
        "SELECT dna_reverse_complement('ATG'::dna);\n"
        "-- Result: CAT\n\n"
        "-- GC content percentage\n"
        "SELECT dna_gc_content('GCGCATAT'::dna);\n"
        "-- Result: 50.00\n\n"
        "-- Generate k-mers\n"
        "SELECT generate_kmers('ATGCAT'::dna, 3);\n"
        "-- Results: ATG, TGC, GCA, CAT"
    )
    
    # Slide 8: Pattern Matching
    add_content_slide("Pattern Matching with IUPAC Codes", [
        "IUPAC Ambiguity Codes:",
        "• N = Any base (A, C, G, T)",
        "• R = Purine (A, G)",
        "• Y = Pyrimidine (C, T)",
        "• W = Weak (A, T)",
        "• S = Strong (C, G)",
        "• M = Amino (A, C)",
        "• K = Keto (G, T)",
        "",
        "Pattern Matching Example:",
        "• 'ANGTA' matches 'AAGTA', 'ACGTA', 'AGGTA', 'ATGTA'",
        "• Powerful for flexible sequence queries"
    ])
    
    # Slide 9: Indexing
    add_code_slide("Performance - SP-GiST Index",
        "-- Create SP-GiST index\n"
        "CREATE INDEX kmer_idx ON sequences \n"
        "USING spgist (kmer_sequence);\n\n"
        "-- Fast prefix search\n"
        "SELECT * FROM sequences \n"
        "WHERE kmer_sequence ^@ 'ATG';\n\n"
        "-- Pattern matching\n"
        "SELECT * FROM sequences \n"
        "WHERE 'ANG' @> kmer_sequence;\n\n"
        "-- 10-100x faster for pattern searches!"
    )
    
    # Slide 10: Installation
    add_code_slide("Installation - From Source",
        "# Clone the repository\n"
        "git clone https://github.com/Ethanrogge/dna_ext.git\n"
        "cd dna_ext\n\n"
        "# Build and install\n"
        "make\n"
        "sudo make install\n\n"
        "# Create extension in PostgreSQL\n"
        "sudo -u postgres psql \\\n"
        "  -c \"CREATE EXTENSION dna;\""
    )
    
    # Slide 11: Docker Installation
    add_code_slide("Installation - Using Docker",
        "# Build container\n"
        "docker build -t dna_ext:local .\n\n"
        "# Run container\n"
        "docker run -d --name dna_ext_demo \\\n"
        "  -p 5432:5432 dna_ext:local\n\n"
        "# Access PostgreSQL\n"
        "docker exec -it dna_ext_demo bash\n"
        "psql -U postgres -d dna_demo"
    )
    
    # Slide 12: Real Data Import
    add_content_slide("Working with Real NCBI Data", [
        "Steps to Import Real Genomic Data:",
        "",
        "1. Install SRA Toolkit",
        "• sudo apt install sra-toolkit -y",
        "",
        "2. Download Dataset",
        "• fastq-dump --split-spot --gzip SRR2584863",
        "",
        "3. Extract Sequences",
        "• zcat file.fastq.gz | awk 'NR%4==2' > sequences.txt",
        "",
        "4. Import to PostgreSQL",
        "• COPY dna_reads(seq) FROM PROGRAM 'cat sequences.txt'",
        "",
        "Test with real genomic data from NCBI SRA!"
    ])
    
    # Slide 13: Use Cases
    add_content_slide("Practical Applications", [
        "🧬 Genomic Research",
        "• Store and query gene sequences",
        "• Identify conserved regions",
        "• Analyze mutations and variants",
        "",
        "🔬 Bioinformatics Pipelines",
        "• K-mer counting for assembly",
        "• Sequence similarity searches",
        "• Motif discovery",
        "",
        "🏥 Clinical Applications",
        "• Pathogen detection",
        "• Drug resistance markers",
        "• Diagnostic sequence matching"
    ])
    
    # Slide 14: Demo Example
    add_code_slide("Demo: Complete Workflow",
        "-- Create table\n"
        "CREATE TABLE dna_sequences (\n"
        "  id SERIAL PRIMARY KEY,\n"
        "  name VARCHAR(255),\n"
        "  sequence dna\n"
        ");\n\n"
        "-- Insert data\n"
        "INSERT INTO dna_sequences (name, sequence) \n"
        "VALUES ('Beta-globin', \n"
        "  'ATGGTGCACCTGACTCCTGAGGAGAAGTCTGCCGTTACT');\n\n"
        "-- Analyze\n"
        "SELECT name, length(sequence) as len,\n"
        "  dna_gc_content(sequence) as gc\n"
        "FROM dna_sequences;"
    )
    
    # Slide 15: K-mer Analysis Demo
    add_code_slide("Demo: K-mer Frequency Analysis",
        "-- Generate k-mers\n"
        "CREATE TABLE kmers AS\n"
        "SELECT k.kmer FROM dna_sequences,\n"
        "  generate_kmers(sequence, 5) AS k(kmer);\n\n"
        "-- Count frequencies\n"
        "SELECT kmer, COUNT(*) as frequency\n"
        "FROM kmers GROUP BY kmer\n"
        "ORDER BY frequency DESC LIMIT 10;\n\n"
        "-- Create index\n"
        "CREATE INDEX ON kmers USING spgist (kmer);"
    )
    
    # Slide 16: Performance Benchmarks
    add_content_slide("Performance Benefits", [
        "Storage Efficiency:",
        "• 2-bit encoding per DNA base",
        "• 75% storage reduction vs text",
        "• A=00, C=01, G=10, T=11",
        "",
        "Query Performance:",
        "• Without index: O(n) sequential scan",
        "• With SP-GiST: O(log n) search",
        "• Real-world: 5000ms → 50ms",
        "",
        "Scalability:",
        "• Tested with 100,000+ sequences",
        "• Handles millions of k-mers",
        "• ~20% storage overhead for indexes"
    ])
    
    # Slide 17: Advantages
    add_content_slide("Why Choose DNA Extension?", [
        "✅ Performance",
        "• Native C implementation",
        "• Optimized 2-bit encoding",
        "• Advanced indexing structures",
        "",
        "✅ Convenience",
        "• No external tools needed",
        "• Standard SQL interface",
        "• Seamless PostgreSQL integration",
        "",
        "✅ Flexibility",
        "• Multiple data types for different needs",
        "• IUPAC pattern matching",
        "• Extensible architecture"
    ])
    
    # Slide 18: Comparison
    add_content_slide("DNA Extension vs Alternatives", [
        "Comparison with Other Tools:",
        "",
        "DNA Extension:",
        "• ✅ Native database integration",
        "• ✅ SQL queries",
        "• ✅ Advanced indexing",
        "• ✅ Low learning curve (SQL)",
        "",
        "BioPerl/BioPython:",
        "• ❌ No database integration",
        "• ❌ Requires data export",
        "• ⚠️ Higher learning curve",
        "",
        "BLAST:",
        "• ❌ Not database-native",
        "• ⚠️ Different use case (alignment)"
    ])
    
    # Slide 19: Future Enhancements
    add_content_slide("Future Roadmap", [
        "Short Term:",
        "• Support for longer k-mers (>32)",
        "• Additional IUPAC operations",
        "• Sequence alignment functions",
        "• Hash-based indexing",
        "",
        "Long Term:",
        "• Protein sequence support (20 amino acids)",
        "• Quality score integration (FASTQ)",
        "• Parallel processing for large datasets",
        "• Machine learning integration",
        "",
        "Community:",
        "• Extended documentation and tutorials",
        "• Contribution guidelines"
    ])
    
    # Slide 20: Best Practices
    add_content_slide("Best Practices & Recommendations", [
        "Data Management:",
        "• Use appropriate type for your use case",
        "  - dna for storage",
        "  - kmer for searching",
        "  - qkmer for patterns",
        "• Create indexes on frequently queried columns",
        "",
        "Query Optimization:",
        "• Use specific k-mer lengths",
        "• Leverage prefix operators (^@)",
        "• Combine with standard SQL",
        "",
        "Performance Tuning:",
        "• Adjust work_mem for large operations",
        "• Monitor index usage",
        "• Consider partitioning for very large datasets"
    ])
    
    # Slide 21: Conclusion
    add_content_slide("Conclusion", [
        "Goals Achieved:",
        "• ✅ Native DNA types in PostgreSQL",
        "• ✅ Efficient storage and operations",
        "• ✅ Advanced pattern matching",
        "• ✅ Production-ready implementation",
        "",
        "Key Takeaways:",
        "• Databases can efficiently handle genomic data",
        "• Custom types enable domain-specific optimizations",
        "• SQL is powerful for bioinformatics queries",
        "• Open source fosters innovation",
        "",
        "Future Vision:",
        "• Become the standard for DNA sequence storage",
        "  in PostgreSQL databases"
    ])
    
    # Slide 22: Thank You
    add_title_slide(
        "Thank You!",
        "Questions?"
    )
    
    # Add contact info to last slide
    last_slide = prs.slides[-1]
    contact_box = last_slide.shapes.add_textbox(Inches(2), Inches(5), Inches(6), Inches(1.5))
    tf = contact_box.text_frame
    tf.text = "GitHub: https://github.com/Ethanrogge/dna_ext\n\nRepository: Ethanrogge/dna_ext\n\nContributions Welcome!"
    for paragraph in tf.paragraphs:
        paragraph.alignment = PP_ALIGN.CENTER
        paragraph.font.size = Pt(18)
        paragraph.font.color.rgb = BLUE
    
    return prs

def main():
    print("Generating DNA Extension PowerPoint presentation...")
    prs = create_presentation()
    
    # Use relative path from script location
    script_dir = os.path.dirname(os.path.abspath(__file__))
    output_file = os.path.join(script_dir, "DNA_Extension_Presentation.pptx")
    prs.save(output_file)
    
    print(f"✅ Presentation created successfully!")
    print(f"📄 File: {output_file}")
    print(f"📊 Total slides: {len(prs.slides)}")

if __name__ == "__main__":
    main()
